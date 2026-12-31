#include <vector>
#include <iostream>
#include <clang-c/Index.h>


bool is_top_scope(CXCursor c) {
	CXCursor semantic_parent = clang_getCursorSemanticParent(c);
	CXCursorKind kind = clang_getCursorKind(semantic_parent);

	return kind == CXCursorKind::CXCursor_TranslationUnit;
}


// these are global variables because they need to be accessed by the
// `print_static_def_use` function
//
// In the interest of development I'm keeping this arrangement, but in
// the future I should pass the relevant data structures to `client_data`
static CXCursorSet static_decl_set;
static CXFile current_file;
std::vector<std::pair<unsigned, unsigned>> edit_ranges;


bool validate_edit_ranges(const std::vector<std::pair<unsigned, unsigned>>& edit_ranges) {
	// at this point the file ranges already belong to a single file
	if (edit_ranges.size() < 1) {
		return true;
	}

	unsigned last_end = 0;

	for (const auto [start, end] : edit_ranges) {
		const bool ok = (last_end < start) and (start < end);

		if (not ok) {
			return false;
		}

		last_end = end;
	}

	return true;
}


CXChildVisitResult print_static_def_use(CXCursor current_cursor, CXCursor parent, CXClientData client_data) {
	CXCursorKind cursor_kind = clang_getCursorKind(current_cursor);

	if (is_top_scope(current_cursor) and clang_isDeclaration(cursor_kind)) {
		CXLinkageKind linkage_kind = clang_getCursorLinkage(current_cursor);

		if (linkage_kind == CXLinkageKind::CXLinkage_Internal) {
			// CXLinkage_Internal correspond to static declarations
			clang_CXCursorSet_insert(static_decl_set, current_cursor);
		}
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
				edit_ranges.push_back({offset_start, offset_end});

				CXString current_cursor_name = clang_getCursorDisplayName(current_cursor);
				CXString referenced_cursor_name = clang_getCursorDisplayName(referenced_cursor);

				std::cout
					<< clang_getCString(current_cursor_name)
					<< " references "
					<< clang_getCString(referenced_cursor_name)
					<< " from "
					<< offset_start
					<< " to "
					<< offset_end
					<< "\n";

				clang_disposeString(current_cursor_name);
				clang_disposeString(referenced_cursor_name);
			}
		}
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
			CXTranslationUnit_None
		);
		CXCursor cursor = clang_getTranslationUnitCursor(unit);
		current_file = clang_getFile(unit, file_name);

		clang_visitChildren(
			cursor,
			print_static_def_use,
			nullptr
		);

		if (not validate_edit_ranges(edit_ranges)) {
			std::cerr << "Something is wrong with the ranges\n";
			return 1;
		}

		clang_disposeTranslationUnit(unit);
		clang_disposeIndex(index);

		clang_disposeCXCursorSet(static_decl_set);
	}

	return 0;
}

