#include <iostream>
#include <clang-c/Index.h>


class AstWalker {
	// This class is used as a container for the data structures I need
	// to discover colliding static declarations across translation units
public:
	AstWalker() {}

	CXChildVisitResult visit_children(CXCursor current_cursor, CXCursor parent) {
		CXCursorKind cursor_kind = clang_getCursorKind(current_cursor);

		const bool is_declaration = (
			(cursor_kind == CXCursorKind::CXCursor_FunctionDecl) or
			(cursor_kind == CXCursorKind::CXCursor_VarDecl)
		);

		if (is_declaration) {
			CXCursor lexical_parent = clang_getCursorLexicalParent(current_cursor);
			const bool is_top_scope =
				(clang_getCursorKind(lexical_parent) == CXCursorKind::CXCursor_TranslationUnit);

			if (is_top_scope) {
				CXLinkageKind linkage_kind = clang_getCursorLinkage(current_cursor);

				if (linkage_kind == CXLinkageKind::CXLinkage_Internal) {
					CXString current_display_name =
						clang_getCursorDisplayName(current_cursor);

					std::cerr << clang_getCString(current_display_name) << "\n";
					clang_disposeString(current_display_name);
				}
			}
		}

		return CXChildVisit_Recurse;
	}

private:
};


int main(int argc, char* argv[]) {
	if (argc < 2) {
		std::cerr << "No input files... quitting" << std::endl;
		return 1;
	}

	for (int i = 1; i < argc; ++i) {
		CXIndex index = clang_createIndex(0, 0);
		CXTranslationUnit unit = clang_parseTranslationUnit(
			index,
			argv[i],
			nullptr, 0,
			nullptr, 0,
			CXTranslationUnit_None
		);
		CXCursor cursor = clang_getTranslationUnitCursor(unit);

		AstWalker walker;
		clang_visitChildren(
			cursor,
			[](CXCursor current_cursor, CXCursor parent, CXClientData client_data) {
				AstWalker* walker = (AstWalker*)client_data;

				return walker->visit_children(current_cursor, parent);
			},
			&walker
		);
	}

	return 0;
}

