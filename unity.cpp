#include <vector>
#include <iostream>
#include <clang-c/Index.h>


bool is_cursor_at_top_scope(CXCursor c) {
	CXCursor semantic_parent = clang_getCursorSemanticParent(c);
	CXCursorKind kind = clang_getCursorKind(semantic_parent);

	return kind == CXCursorKind::CXCursor_TranslationUnit;
}


bool is_from_macro(CXCursor c) {
	CXSourceLocation loc = clang_getCursorLocation(c);
	unsigned file_location_offset;
	unsigned spelling_location_offset;
	unsigned expansion_location_offset;

	clang_getFileLocation     (loc, nullptr, nullptr, nullptr, &file_location_offset);
	clang_getSpellingLocation (loc, nullptr, nullptr, nullptr, &spelling_location_offset);
	clang_getExpansionLocation(loc, nullptr, nullptr, nullptr, &expansion_location_offset);

	return expansion_location_offset != spelling_location_offset;
}


// For the moment I'm keeping a global state for the `print_static_def_use`
// function.
//
// There are tradeoffs for this choice:
//   + I don't have to pass a `CXClientData` to the ast walker function
//   + the `edit_ranges` vector can reuse the memory allocations
//   - I have to remember to cleanup the data structures after each call
//
// I'm debated to change it
static CXCursorSet static_decl_set;
static CXFile current_file;

struct EditInfo {
	CXFile file;
	unsigned offset_start;
	unsigned offset_end;
	CXCursor cursor;

	bool operator==(const EditInfo& other) const {
		const bool same_file = clang_File_isEqual(file, other.file) != 0;

		return same_file
		   and offset_start == other.offset_start
		   and offset_end == other.offset_end;
	}
};


std::ostream& operator<< (std::ostream& out, const EditInfo& edit_info) {
	CXString filename = clang_getFileName(edit_info.file);

	CXCursorKind cursor_kind = clang_getCursorKind(edit_info.cursor);
	CXString cursor_name = clang_getCursorDisplayName(edit_info.cursor);
	CXString cursor_kind_name = clang_getCursorKindSpelling(cursor_kind);


	out
		<< "In file "
		<< clang_getCString(filename)
		<< " from "
		<< edit_info.offset_start
		<< " to "
		<< edit_info.offset_end
		<< " cursor of kind "
		<< clang_getCString(cursor_kind_name)
		<< " named "
		<< clang_getCString(cursor_name);

	clang_disposeString(filename);
	clang_disposeString(cursor_name);
	clang_disposeString(cursor_kind_name);

	return out;
}


std::vector<EditInfo> edit_ranges;


bool validate_edit_ranges(const std::vector<EditInfo>& edit_ranges) {
	// at this point the file ranges already belong to a single file
	if (edit_ranges.size() < 1) {
		return true;
	}

	// this is slightly wrong. There may be a problem when
	// start = 0
	unsigned last_end = 0;
	bool res = true;

	for (const auto &edit_info : edit_ranges) {
		const auto start = edit_info.offset_start;
		const auto end = edit_info.offset_end;
		const bool ok = (last_end < start) and (start < end);

		if (not ok) {
			std::cerr << edit_info << std::endl;
			res = false;
		}

		last_end = end;
	}

	return res;
}


CXChildVisitResult print_static_def_use(CXCursor current_cursor, CXCursor parent, CXClientData client_data) {
	CXCursorKind cursor_kind = clang_getCursorKind(current_cursor);
	CXLinkageKind linkage_kind = clang_getCursorLinkage(current_cursor);

	const bool is_at_top_scope = is_cursor_at_top_scope(current_cursor);
	const bool is_declaration  = (clang_isDeclaration(cursor_kind) > 0);
	const bool is_static       = (linkage_kind == CXLinkageKind::CXLinkage_Internal);

	if (is_at_top_scope and is_declaration and is_static) {
		clang_CXCursorSet_insert(static_decl_set, current_cursor);
	} else if (cursor_kind == CXCursorKind::CXCursor_DeclRefExpr) {
		// I found experimentally that CXCursor_DeclRefExpr is the right kind
		CXCursor referenced_cursor = clang_getCursorReferenced(current_cursor);

		if (clang_CXCursorSet_contains(static_decl_set, referenced_cursor)) {
			CXFile file;
			unsigned offset_start, offset_end;

			CXSourceRange range = clang_getCursorExtent(current_cursor);
			clang_getFileLocation(clang_getRangeStart(range), &file, nullptr, nullptr, &offset_start);
			clang_getFileLocation(clang_getRangeEnd  (range), &file, nullptr, nullptr, &offset_end);

			// we need to edit only the instances that belong to the current file,
			// not the ones that come from included files
			if (clang_File_isEqual(file, current_file)) {
				// @debug: I test if the cursor comes from a macro expansion
				if (not is_from_macro(current_cursor)) {
					edit_ranges.push_back({file, offset_start, offset_end, current_cursor});
				}
			}
		}
	} else if (cursor_kind == CXCursorKind::CXCursor_MacroExpansion) {
		// there is also the possibility that a variable or function is referenced
		// from a macro expansion
		//
		// in this case we can't modify the file after the preprocessing and we would
		// have to intervene at the macro definition level :(
		//
		// it seems that a MacroExpansion node has no children
		// sadly we don't get a MacroExpansion where the macro is actually used
		return CXChildVisit_Continue;
	}

	return CXChildVisit_Recurse;
}


int main(int argc, char* argv[]) {
	if (argc < 2) {
		std::cerr << "No input files... quitting" << std::endl;
		return 1;
	}

	for (int i = 1; i < argc; ++i) {
		const char* file_name = argv[i];

		static_decl_set = clang_createCXCursorSet();
		edit_ranges.clear();

		CXIndex index = clang_createIndex(0, 0);
		CXTranslationUnit unit = clang_parseTranslationUnit(
			index,
			file_name,
			nullptr, 0,
			nullptr, 0,
			CXTranslationUnit_DetailedPreprocessingRecord
		);
		CXCursor cursor = clang_getTranslationUnitCursor(unit);
		current_file = clang_getFile(unit, file_name);

		clang_visitChildren(
			cursor,
			print_static_def_use,
			nullptr
		);

		validate_edit_ranges(edit_ranges);

		clang_disposeTranslationUnit(unit);
		clang_disposeIndex(index);
		clang_disposeCXCursorSet(static_decl_set);
	}

	return 0;
}

