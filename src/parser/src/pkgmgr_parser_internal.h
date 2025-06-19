// copyright



#ifndef __PKGMGR_PARSER_INTERNAL_H__
#define __PKGMGR_PARSER_INTERNAL_H__

#ifndef API
#define API __attribute__ ((visibility("default")))
#endif

int pkgmgr_parser_check_and_create_db(uid_t uid);
int pkgmgr_parser_initialize_db(uid_t uid);
void pkgmgr_parser_close_db(void);

#endif				/* __PKGMGR_PARSER_INTERNAL_H__ */
