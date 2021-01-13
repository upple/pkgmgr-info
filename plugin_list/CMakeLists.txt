CONFIGURE_FILE(mdparser_list.txt.in mdparser_list.txt @ONLY)
CONFIGURE_FILE(category_parser_list.txt.in category_parser_list.txt @ONLY)
CONFIGURE_FILE(tag_parser_list.txt.in tag_parser_list.txt @ONLY)

INSTALL(FILES ${CMAKE_CURRENT_BINARY_DIR}/mdparser_list.txt DESTINATION ${SYSCONFDIR}/package-manager/parserlib/metadata)
INSTALL(FILES ${CMAKE_CURRENT_BINARY_DIR}/category_parser_list.txt DESTINATION ${SYSCONFDIR}/package-manager/parserlib/category)
INSTALL(FILES ${CMAKE_CURRENT_BINARY_DIR}/tag_parser_list.txt DESTINATION ${SYSCONFDIR}/package-manager/parserlib)
