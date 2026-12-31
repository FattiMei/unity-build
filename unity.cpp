#include <iostream>
#include <clang-c/Index.h>


bool is_top_scope(CXCursor c) {
	CXCursor semantic_parent = clang_getCursorSemanticParent(c);
	CXCursorKind kind = clang_getCursorKind(semantic_parent);

	return kind == CXCursorKind::CXCursor_TranslationUnit;
}


static CXCursorSet static_decl_set;


CXChildVisitResult print_static_def_use(CXCursor current_cursor, CXCursor parent, CXClientData client_data) {
	CXCursorKind cursor_kind = clang_getCursorKind(current_cursor);

	if (is_top_scope(current_cursor) and clang_isDeclaration(cursor_kind)) {
		CXLinkageKind linkage_kind = clang_getCursorLinkage(current_cursor);

		if (linkage_kind == CXLinkageKind::CXLinkage_Internal) {
			clang_CXCursorSet_insert(static_decl_set, current_cursor);
		}
	} else if (cursor_kind == CXCursorKind::CXCursor_DeclRefExpr) {
		CXCursor referenced_cursor = clang_getCursorReferenced(current_cursor);

		if (clang_CXCursorSet_contains(static_decl_set, referenced_cursor)) {
			CXString current_cursor_name = clang_getCursorDisplayName(current_cursor);
			CXString referenced_cursor_name = clang_getCursorDisplayName(referenced_cursor);

			std::cout
				<< clang_getCString(current_cursor_name)
				<< " references "
				<< clang_getCString(referenced_cursor_name)
				<< "\n";

			clang_disposeString(current_cursor_name);
			clang_disposeString(referenced_cursor_name);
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
		static_decl_set = clang_createCXCursorSet();

		CXIndex index = clang_createIndex(0, 0);
		CXTranslationUnit unit = clang_parseTranslationUnit(
			index,
			argv[i],
			nullptr, 0,
			nullptr, 0,
			CXTranslationUnit_None
		);
		CXCursor cursor = clang_getTranslationUnitCursor(unit);

		clang_visitChildren(
			cursor,
			print_static_def_use,
			nullptr
		);

		clang_disposeTranslationUnit(unit);
		clang_disposeIndex(index);
		clang_disposeCXCursorSet(static_decl_set);
	}

	return 0;
}

