#include <iostream>
#include <clang-c/Index.h>


CXChildVisitResult print_every_node(CXCursor current_cursor, CXCursor parent, CXClientData client_data) {
	CXCursorKind cursor_kind = clang_getCursorKind(current_cursor);

	CXString cursor_name = clang_getCursorDisplayName(current_cursor);
	CXString cursor_kind_spelling = clang_getCursorKindSpelling(cursor_kind);

	std::cout
		<< clang_getCString(cursor_name)
		<< " of kind "
		<< clang_getCString(cursor_kind_spelling)
		<< "\n";

	clang_disposeString(cursor_name);
	clang_disposeString(cursor_kind_spelling);

	return CXChildVisit_Recurse;
}


int main(int argc, char* argv[]) {
	if (argc < 2) {
		std::cerr << "No input files... quitting" << std::endl;
		return 1;
	}

	for (int i = 1; i < argc; ++i) {
		const char* file_name = argv[i];

		CXIndex index = clang_createIndex(0, 0);
		CXTranslationUnit unit = clang_parseTranslationUnit(
			index,
			file_name,
			nullptr, 0,
			nullptr, 0,
			CXTranslationUnit_DetailedPreprocessingRecord
		);
		CXCursor cursor = clang_getTranslationUnitCursor(unit);

		clang_visitChildren(
			cursor,
			print_every_node,
			nullptr
		);

		clang_disposeTranslationUnit(unit);
		clang_disposeIndex(index);
	}

	return 0;
}

