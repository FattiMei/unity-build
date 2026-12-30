#include <map>
#include <string>
#include <iostream>
#include <clang-c/Index.h>


bool is_top_scope(CXCursor c) {

}


struct AstData {
	// this variable is used to check if the current cursor
	// is at the top of the scope
	CXCursor top_scope_cursor;
};


int main(int argc, char* argv[]) {
	if (argc < 2) {
		std::cerr << "No input files... quitting" << std::endl;
		return 1;
	}

	for (int i = 1; i < argc; ++i) {
		std::cout << argv[i] << std::endl;
	}

	CXIndex index = clang_createIndex(0, 0);
	CXTranslationUnit unit = clang_parseTranslationUnit(
		index,
		argv[1],
		nullptr, 0,
		nullptr, 0,
		CXTranslationUnit_None
	);
	CXCursor cursor = clang_getTranslationUnitCursor(unit);

	clang_visitChildren(
		cursor,
		[](CXCursor current_cursor, CXCursor parent, CXClientData client_data) {
			CXCursor *top_cursor = (CXCursor*)client_data;

			CXCursorKind cursor_kind = clang_getCursorKind(current_cursor);
			CXType cursor_type = clang_getCursorType(current_cursor);

			const auto is_top_scope = clang_equalCursors(parent, *top_cursor);
			const bool is_func_or_var_declaration =
				(cursor_kind == CXCursorKind::CXCursor_FunctionDecl) or
				(cursor_kind == CXCursorKind::CXCursor_VarDecl);

			if (is_top_scope and is_func_or_var_declaration) {
				CXLinkageKind linkage_kind = clang_getCursorLinkage(current_cursor);

				if (linkage_kind == CXLinkageKind::CXLinkage_Internal) {
					CXString current_display_name = clang_getCursorDisplayName(current_cursor);

					std::cerr
						<< "Found a static declaration at top scope! "
						<< clang_getCString(current_display_name)
						<< "\n";

					clang_disposeString(current_display_name);
				}
			}

			return CXChildVisit_Recurse;
		},
		&cursor
	);

	return 0;
}

