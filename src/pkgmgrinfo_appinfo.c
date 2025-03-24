#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/types.h>
#include <dlfcn.h>

#include <glib.h>

#include "pkgmgr-info.h"
#include "pkgmgrinfo_debug.h"
#include "pkgmgrinfo_extension.h"
#include "pkgmgrinfo_private.h"
#include "pkgmgr_parser.h"
#include "manager/pkginfo_manager.h"

static bool _get_bool_value(const char *str)
{
	if (str && !strcmp(str, "true"))
		return true;
	else
		return false;
}

static void __cleanup_appinfo(pkgmgr_appinfo_x *data)
{
	pkgmgr_appinfo_x *info = data;

	if (info != NULL) {
		if (info->package)
			free((void *)info->package);
		if (info->locale)
			free((void *)info->locale);

		pkgmgrinfo_basic_free_application(info->app_info);
		free((void *)info);
	}
}

static void __free_applications(gpointer data)
{
	pkgmgrinfo_basic_free_application((application_x *)data);
}

static gint __disable_chk_func(gconstpointer data1, gconstpointer data2)
{
	pkgmgrinfo_node_x *node = (pkgmgrinfo_node_x *)data1;
	pkgmgrinfo_appinfo_disable_type value = GPOINTER_TO_INT(data2);

	if (value == E_APPINFO_DISABLE_TYPE_PKG)
		return (node->prop == E_PMINFO_APPINFO_PROP_PKG_DISABLE)
				? 0 : 1;
	else
		return (node->prop == E_PMINFO_APPINFO_PROP_APP_DISABLE)
				? 0 : 1;
}

static bool __check_disable_filter_exist(pkgmgrinfo_filter_x *filter,
		pkgmgrinfo_appinfo_disable_type type)
{
	GSList *link;

	if (filter == NULL)
		return false;

	link = g_slist_find_custom(filter->list,
			GINT_TO_POINTER(type), __disable_chk_func);
	if (link)
		return true;

	return false;
}

static int _pkgmgrinfo_get_appinfo(const char *appid, uid_t uid,
	pkgmgrinfo_appinfo_filter_h filter, pkgmgrinfo_appinfo_h *handle)
{
	int ret = PMINFO_R_OK;
	GHashTable *list;
	pkgmgr_appinfo_x *info;

	if (appid == NULL || filter == NULL || handle == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	list = g_hash_table_new_full(g_str_hash, g_str_equal, NULL,
			__free_applications);
	if (list == NULL)
		return PMINFO_R_ERROR;

	ret = _appinfo_get_applications(uid, filter,
			PMINFO_APPINFO_GET_ALL, list);
	if (ret != PMINFO_R_OK) {
		g_hash_table_destroy(list);
		return ret;
	}

	if (!g_hash_table_size(list) || !g_hash_table_lookup(list, appid) ||
		((application_x *)g_hash_table_lookup(list, appid))->package == NULL) {
		_LOGD("appinfo for [%s] is not existed for user [%d]",
				appid, uid);
		g_hash_table_destroy(list);
		return PMINFO_R_ENOENT;
	}

	info = calloc(1, sizeof(pkgmgr_appinfo_x));
	if (info == NULL) {
		_LOGE("out of memory");
		g_hash_table_destroy(list);
		return PMINFO_R_ERROR;
	}

	info->app_info = (application_x *)g_hash_table_lookup(list, appid);
	info->locale = strdup(info->app_info->locale);
	if (!info->locale) {
		_LOGE("out of memory");
		g_hash_table_destroy(list);
		free(info);
		return PMINFO_R_ERROR;
	}
	info->package = strdup(info->app_info->package);
	if (!info->package) {
		_LOGE("out of memory");
		free(info->locale);
		g_hash_table_destroy(list);
		free(info);
		return PMINFO_R_ERROR;
	}

	/* just free list only */
	g_hash_table_steal(list, (gconstpointer)appid);
	g_hash_table_destroy(list);

	*handle = info;

	return ret;
}

API int pkgmgrinfo_appinfo_get_usr_disabled_appinfo(
		const char *appid, uid_t uid, pkgmgrinfo_appinfo_h *handle)
{
	int ret;
	pkgmgrinfo_appinfo_filter_h filter;

	if (appid == NULL || handle == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	ret = pkgmgrinfo_appinfo_filter_create(&filter);
	if (ret != PMINFO_R_OK)
		return ret;

	ret = pkgmgrinfo_appinfo_filter_add_string(filter,
			PMINFO_APPINFO_PROP_APP_ID, appid);
	if (ret != PMINFO_R_OK) {
		pkgmgrinfo_appinfo_filter_destroy(filter);
		return PMINFO_R_ERROR;
	}

	ret = pkgmgrinfo_appinfo_filter_add_bool(filter,
			PMINFO_APPINFO_PROP_APP_DISABLE, true);
	if (ret != PMINFO_R_OK) {
		pkgmgrinfo_appinfo_filter_destroy(filter);
		return PMINFO_R_ERROR;
	}

	ret = _pkgmgrinfo_get_appinfo(appid, uid, filter, handle);
	pkgmgrinfo_appinfo_filter_destroy(filter);

	return ret;
}

API int pkgmgrinfo_appinfo_get_disabled_appinfo(
		const char *appid, pkgmgrinfo_appinfo_h *handle)
{
	return pkgmgrinfo_appinfo_get_usr_disabled_appinfo(
			appid, _getuid(), handle);
}

static char *__get_real_appid(const char *appid)
{
	char *str;
	char *saveptr;
	char *token;

	str = strdup(appid);
	if (str == NULL)
		return NULL;

	token = strtok_r(str, "::", &saveptr);
	if (token == NULL)
		return str;

	LOGD("Real appid = %s", token);
	token = strdup(token);
	free(str);
	return token;
}

API int pkgmgrinfo_appinfo_get_usr_appinfo(const char *appid, uid_t uid,
		pkgmgrinfo_appinfo_h *handle)
{
	int ret;
	pkgmgrinfo_appinfo_filter_h filter;
	char *real_appid;

	if (appid == NULL || handle == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	ret = pkgmgrinfo_appinfo_filter_create(&filter);
	if (ret != PMINFO_R_OK)
		return ret;

	real_appid = __get_real_appid(appid);
	if (real_appid == NULL) {
		LOGE("Out of memory");
		pkgmgrinfo_appinfo_filter_destroy(filter);
		return PMINFO_R_ERROR;
	}

	ret = pkgmgrinfo_appinfo_filter_add_string(filter,
			PMINFO_APPINFO_PROP_APP_ID, real_appid);
	if (ret != PMINFO_R_OK) {
		pkgmgrinfo_appinfo_filter_destroy(filter);
		free(real_appid);
		return PMINFO_R_ERROR;
	}

	ret = pkgmgrinfo_appinfo_filter_add_bool(filter,
			PMINFO_APPINFO_PROP_APP_DISABLE, false);
	if (ret != PMINFO_R_OK) {
		pkgmgrinfo_appinfo_filter_destroy(filter);
		free(real_appid);
		return PMINFO_R_ERROR;
	}

	ret = pkgmgrinfo_appinfo_filter_add_bool(filter,
			PMINFO_APPINFO_PROP_PKG_DISABLE, false);
	if (ret != PMINFO_R_OK) {
		pkgmgrinfo_appinfo_filter_destroy(filter);
		free(real_appid);
		return PMINFO_R_ERROR;
	}

	ret = _pkgmgrinfo_get_appinfo(real_appid, uid, filter, handle);
	free(real_appid);
	pkgmgrinfo_appinfo_filter_destroy(filter);
	return ret;
}

API int pkgmgrinfo_appinfo_get_appinfo(
		const char *appid, pkgmgrinfo_appinfo_h *handle)
{
	return pkgmgrinfo_appinfo_get_usr_appinfo(appid, _getuid(), handle);
}

API int pkgmgrinfo_appinfo_get_usr_all_appinfo(const char *appid, uid_t uid,
		pkgmgrinfo_appinfo_h *handle)
{
	int ret;
	pkgmgrinfo_appinfo_filter_h filter;

	if (appid == NULL || handle == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	ret = pkgmgrinfo_appinfo_filter_create(&filter);
	if (ret != PMINFO_R_OK)
		return ret;

	ret = pkgmgrinfo_appinfo_filter_add_string(filter,
			PMINFO_APPINFO_PROP_APP_ID, appid);
	if (ret != PMINFO_R_OK) {
		pkgmgrinfo_appinfo_filter_destroy(filter);
		return PMINFO_R_ERROR;
	}

	ret = pkgmgrinfo_appinfo_filter_add_bool(filter,
			PMINFO_APPINFO_PROP_APP_CHECK_STORAGE, false);
	if (ret != PMINFO_R_OK) {
		pkgmgrinfo_appinfo_filter_destroy(filter);
		return PMINFO_R_ERROR;
	}

	ret = _pkgmgrinfo_get_appinfo(appid, uid, filter, handle);
	pkgmgrinfo_appinfo_filter_destroy(filter);

	return ret;
}

API int pkgmgrinfo_appinfo_get_all_appinfo(
		const char *appid, pkgmgrinfo_appinfo_h *handle)
{
	return pkgmgrinfo_appinfo_get_usr_all_appinfo(appid, _getuid(), handle);
}

static gpointer __copy_str(gconstpointer src, gpointer data)
{
	const char *tmp = (const char *)src;
	char *buffer;

	buffer = strdup(tmp);
	if (buffer == NULL) {
		LOGE("memory alloc failed");
		*(int *)data = -1;
		return NULL;
	}

	return buffer;
}

static gpointer __copy_label(gconstpointer src, gpointer data)
{
	label_x *tmp = (label_x *)src;
	label_x *label;

	label = calloc(1, sizeof(label_x));
	if (label == NULL) {
		LOGE("memory alloc failed");
		*(int *)data = -1;
		return NULL;
	}

	if (tmp->name)
		label->name = strdup(tmp->name);
	if (tmp->text)
		label->text = strdup(tmp->text);
	if (tmp->lang)
		label->lang = strdup(tmp->lang);

	return label;
}

static gpointer __copy_icon(gconstpointer src, gpointer data)
{
	icon_x *tmp = (icon_x *)src;
	icon_x *icon;

	icon = calloc(1, sizeof(icon_x));
	if (icon == NULL) {
		LOGE("memory alloc failed");
		*(int *)data = -1;
		return NULL;
	}

	if (tmp->text)
		icon->text = strdup(tmp->text);
	if (tmp->lang)
		icon->lang = strdup(tmp->lang);
	if (tmp->section)
		icon->section = strdup(tmp->section);
	if (tmp->size)
		icon->size = strdup(tmp->size);
	if (tmp->resolution)
		icon->resolution = strdup(tmp->resolution);

	return icon;
}

static gpointer __copy_metadata(gconstpointer src, gpointer data)
{
	metadata_x *tmp = (metadata_x *)src;
	metadata_x *metadata;

	metadata = calloc(1, sizeof(metadata_x));
	if (metadata == NULL) {
		LOGE("memory alloc failed");
		*(int *)data = -1;
		return NULL;
	}

	if (tmp->key)
		metadata->key = strdup(tmp->key);
	if (tmp->value)
		metadata->value = strdup(tmp->value);

	return metadata;
}

static gpointer __copy_datacontrol(gconstpointer src, gpointer data)
{
	datacontrol_x *tmp = (datacontrol_x *)src;
	datacontrol_x *datacontrol;

	datacontrol = calloc(1, sizeof(datacontrol_x));
	if (datacontrol == NULL) {
		LOGE("memory alloc failed");
		*(int *)data = -1;
		return NULL;
	}

	if (tmp->providerid)
		datacontrol->providerid = strdup(tmp->providerid);
	if (tmp->access)
		datacontrol->access = strdup(tmp->access);
	if (tmp->type)
		datacontrol->type = strdup(tmp->type);
	if (tmp->trusted)
		datacontrol->trusted = strdup(tmp->trusted);

	return datacontrol;
}

static gpointer __copy_appcontrol(gconstpointer src, gpointer data)
{
	appcontrol_x *tmp = (appcontrol_x *)src;
	appcontrol_x *appcontrol;

	appcontrol = calloc(1, sizeof(appcontrol_x));
	if (appcontrol == NULL) {
		LOGE("memory alloc failed");
		*(int *)data = -1;
		return NULL;
	}

	if (tmp->operation)
		appcontrol->operation = strdup(tmp->operation);
	if (tmp->uri)
		appcontrol->uri = strdup(tmp->uri);
	if (tmp->mime)
		appcontrol->mime = strdup(tmp->mime);

	return appcontrol;
}

static gpointer __copy_splashscreens(gconstpointer src, gpointer data)
{
	splashscreen_x *tmp = (splashscreen_x *)src;
	splashscreen_x *splashscreen;

	splashscreen = (splashscreen_x *)calloc(1, sizeof(splashscreen_x));
	if (splashscreen == NULL) {
		LOGE("memory alloc failed");
		*(int *)data = -1;
		return NULL;
	}

	if (tmp->src)
		splashscreen->src = strdup(tmp->src);
	if (tmp->type)
		splashscreen->type = strdup(tmp->type);
	if (tmp->orientation)
		splashscreen->orientation = strdup(tmp->orientation);
	if (tmp->indicatordisplay)
		splashscreen->indicatordisplay = strdup(tmp->indicatordisplay);
	if (tmp->operation)
		splashscreen->operation = strdup(tmp->operation);
	if (tmp->color_depth)
		splashscreen->color_depth = strdup(tmp->color_depth);

	return splashscreen;
}

static gpointer __copy_res_control(gconstpointer src, gpointer data)
{
	res_control_x *tmp = (res_control_x *)src;
	res_control_x *res_control;

	res_control = (res_control_x *)calloc(1, sizeof(res_control_x));
	if (res_control == NULL) {
		LOGE("memory alloc failed");
		*(int *)data = -1;
		return NULL;
	}

	if (tmp->res_type)
		res_control->res_type = strdup(tmp->res_type);
	if (tmp->min_res_version)
		res_control->min_res_version = strdup(tmp->min_res_version);
	if (tmp->max_res_version)
		res_control->max_res_version = strdup(tmp->max_res_version);
	if (tmp->auto_close)
		res_control->auto_close = strdup(tmp->auto_close);

	return res_control;
}

static int _appinfo_copy_appinfo(
		application_x **application, application_x *data)
{
	application_x *app_info;
	int ret;

	app_info = calloc(1, sizeof(application_x));
	if (app_info == NULL) {
		LOGE("memory alloc failed");
		return PMINFO_R_ERROR;
	}

	if (data->appid != NULL)
		app_info->appid = strdup(data->appid);
	if (data->exec != NULL)
		app_info->exec = strdup(data->exec);
	if (data->nodisplay != NULL)
		app_info->nodisplay = strdup(data->nodisplay);
	if (data->multiple != NULL)
		app_info->multiple = strdup(data->multiple);
	if (data->taskmanage != NULL)
		app_info->taskmanage = strdup(data->taskmanage);
	if (data->type != NULL)
		app_info->type = strdup(data->type);
	if (data->categories != NULL)
		app_info->categories = strdup(data->categories);
	if (data->hwacceleration != NULL)
		app_info->hwacceleration = strdup(data->hwacceleration);
	if (data->screenreader != NULL)
		app_info->screenreader = strdup(data->screenreader);
	if (data->mainapp != NULL)
		app_info->mainapp = strdup(data->mainapp);
	if (data->package != NULL)
		app_info->package = strdup(data->package);
	if (data->recentimage != NULL)
		app_info->recentimage = strdup(data->recentimage);
	if (data->launchcondition != NULL)
		app_info->launchcondition = strdup(data->launchcondition);
	if (data->indicatordisplay != NULL)
		app_info->indicatordisplay = strdup(data->indicatordisplay);
	if (data->portraitimg != NULL)
		app_info->portraitimg = strdup(data->portraitimg);
	if (data->landscapeimg != NULL)
		app_info->landscapeimg = strdup(data->landscapeimg);
	if (data->guestmode_visibility != NULL)
		app_info->guestmode_visibility =
				strdup(data->guestmode_visibility);
	if (data->component != NULL)
		app_info->component = strdup(data->component);
	if (data->permission_type != NULL)
		app_info->permission_type = strdup(data->permission_type);
	if (data->component_type != NULL)
		app_info->component_type = strdup(data->component_type);
	if (data->preload != NULL)
		app_info->preload = strdup(data->preload);
	if (data->submode != NULL)
		app_info->submode = strdup(data->submode);
	if (data->submode_mainid != NULL)
		app_info->submode_mainid = strdup(data->submode_mainid);
	if (data->process_pool != NULL)
		app_info->process_pool = strdup(data->process_pool);
	if (data->installed_storage != NULL)
		app_info->installed_storage = strdup(data->installed_storage);
	if (data->autorestart != NULL)
		app_info->autorestart = strdup(data->autorestart);
	if (data->onboot != NULL)
		app_info->onboot = strdup(data->onboot);
	if (data->support_disable != NULL)
		app_info->support_disable = strdup(data->support_disable);
	if (data->ui_gadget != NULL)
		app_info->ui_gadget = strdup(data->ui_gadget);
	if (data->launch_mode != NULL)
		app_info->launch_mode = strdup(data->launch_mode);
	if (data->package_type != NULL)
		app_info->package_type = strdup(data->package_type);
	if (data->effective_appid != NULL)
		app_info->effective_appid = strdup(data->effective_appid);
	if (data->splash_screen_display != NULL)
		app_info->splash_screen_display =
				strdup(data->splash_screen_display);

	/* GList */
	ret = 0;
	app_info->label = g_list_copy_deep(data->label, __copy_label, &ret);
	if (ret < 0) {
		LOGE("memory alloc failed");
		pkgmgrinfo_basic_free_application(app_info);
		return PMINFO_R_ERROR;
	}

	ret = 0;
	app_info->icon = g_list_copy_deep(data->icon, __copy_icon, &ret);
	if (ret < 0) {
		LOGE("memory alloc failed");
		pkgmgrinfo_basic_free_application(app_info);
		return PMINFO_R_ERROR;
	}

	ret = 0;
	app_info->category = g_list_copy_deep(data->category, __copy_str, &ret);
	if (ret < 0) {
		LOGE("memory alloc failed");
		pkgmgrinfo_basic_free_application(app_info);
		return PMINFO_R_ERROR;
	}

	ret = 0;
	app_info->metadata = g_list_copy_deep(data->metadata,
			__copy_metadata, &ret);
	if (ret < 0) {
		LOGE("memory alloc failed");
		pkgmgrinfo_basic_free_application(app_info);
		return PMINFO_R_ERROR;
	}

	ret = 0;
	app_info->datacontrol = g_list_copy_deep(data->datacontrol,
			__copy_datacontrol, &ret);
	if (ret < 0) {
		LOGE("memory alloc failed");
		pkgmgrinfo_basic_free_application(app_info);
		return PMINFO_R_ERROR;
	}

	ret = 0;
	app_info->appcontrol = g_list_copy_deep(data->appcontrol,
			__copy_appcontrol, &ret);
	if (ret < 0) {
		LOGE("memory alloc failed");
		pkgmgrinfo_basic_free_application(app_info);
		return PMINFO_R_ERROR;
	}

	ret = 0;
	app_info->background_category =
			g_list_copy_deep(data->background_category,
					__copy_str, &ret);
	if (ret < 0) {
		LOGE("memory alloc failed");
		pkgmgrinfo_basic_free_application(app_info);
		return PMINFO_R_ERROR;
	}

	ret = 0;
	app_info->splashscreens = g_list_copy_deep(data->splashscreens,
			__copy_splashscreens, &ret);
	if (ret < 0) {
		LOGE("memory alloc failed");
		pkgmgrinfo_basic_free_application(app_info);
		return PMINFO_R_ERROR;
	}

	ret = 0;
	app_info->res_control = g_list_copy_deep(data->res_control, __copy_res_control, &ret);
	if (ret < 0) {
		LOGE("memory alloc failed");
		pkgmgrinfo_basic_free_application(app_info);
		return PMINFO_R_ERROR;
	}

	*application = app_info;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_clone_appinfo(pkgmgrinfo_appinfo_h handle,
		pkgmgrinfo_appinfo_h *clone)
{
	pkgmgr_appinfo_x *info;
	pkgmgr_appinfo_x *temp = (pkgmgr_appinfo_x *)handle;

	if (handle == NULL)
		return PMINFO_R_EINVAL;

	info = calloc(1, sizeof(pkgmgr_appinfo_x));
	if (info == NULL) {
		LOGE("memory alloc failed");
		return PMINFO_R_ERROR;
	}

	if (temp->package != NULL)
		info->package = strdup(temp->package);
	if (temp->locale != NULL)
		info->locale = strdup(temp->locale);

	info->app_component = temp->app_component;

	if (_appinfo_copy_appinfo(&info->app_info, temp->app_info) < 0) {
		LOGE("appinfo copy failed");
		if (info->package)
			free((void *)info->package);
		if (info->locale)
			free(info->locale);
		free(info);
		return PMINFO_R_ERROR;
	}

	*clone = info;

	return PMINFO_R_OK;
}

static int _appinfo_get_filtered_foreach_appinfo(uid_t uid,
		pkgmgrinfo_filter_x *filter, int flag,
		pkgmgrinfo_app_list_cb app_list_cb,
		void *user_data)
{
	application_x *app;
	pkgmgr_appinfo_x info;
	GHashTable *list;
	GHashTableIter iter;
	gpointer value;
	int ret;

	list = g_hash_table_new_full(g_str_hash, g_str_equal, NULL,
			__free_applications);
	if (list == NULL)
		return PMINFO_R_ERROR;

	ret = _appinfo_get_applications(uid, filter,
			flag | PMINFO_APPINFO_GET_BASICINFO, list);
	if (ret == PMINFO_R_ERROR) {
		g_hash_table_destroy(list);
		return ret;
	}

	g_hash_table_iter_init(&iter, list);
	while (g_hash_table_iter_next(&iter, NULL, &value)) {
		app = (application_x *)value;
		info.app_info = app;
		info.locale = info.app_info->locale;
		info.package = app->package;
		if (app_list_cb(&info, user_data) < 0)
			break;
	}
	g_hash_table_destroy(list);

	return PMINFO_R_OK;
}

static const char *__appcomponent_str(pkgmgrinfo_app_component comp);

API int pkgmgrinfo_appinfo_get_usr_list(pkgmgrinfo_pkginfo_h handle,
		pkgmgrinfo_app_component component,
		pkgmgrinfo_app_list_cb app_func, void *user_data, uid_t uid)
{
	int ret;
	pkgmgrinfo_appinfo_filter_h filter;
	char *pkgid;
	const char *comp_str = NULL;

	if (handle == NULL || app_func == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (pkgmgrinfo_pkginfo_get_pkgid(handle, &pkgid)) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (pkgmgrinfo_appinfo_filter_create(&filter))
		return PMINFO_R_ERROR;

	if (pkgmgrinfo_appinfo_filter_add_string(filter,
				PMINFO_APPINFO_PROP_APP_PACKAGE, pkgid)) {
		pkgmgrinfo_appinfo_filter_destroy(filter);
		return PMINFO_R_ERROR;
	}

	if (pkgmgrinfo_appinfo_filter_add_bool(filter,
			PMINFO_APPINFO_PROP_APP_DISABLE, false)) {
		pkgmgrinfo_appinfo_filter_destroy(filter);
		return PMINFO_R_ERROR;
	}

	comp_str = __appcomponent_str(component);

	if (comp_str) {
		if (pkgmgrinfo_appinfo_filter_add_string(filter,
					PMINFO_APPINFO_PROP_APP_COMPONENT,
					comp_str)) {
			pkgmgrinfo_appinfo_filter_destroy(filter);
			return PMINFO_R_ERROR;
		}
	}

	ret = _appinfo_get_filtered_foreach_appinfo(uid, filter,
			PMINFO_APPINFO_GET_ALL, app_func, user_data);

	pkgmgrinfo_appinfo_filter_destroy(filter);

	return ret;
}

API int pkgmgrinfo_appinfo_get_list(pkgmgrinfo_pkginfo_h handle,
		pkgmgrinfo_app_component component,
		pkgmgrinfo_app_list_cb app_func, void *user_data)
{
	return pkgmgrinfo_appinfo_get_usr_list(handle,
			component, app_func, user_data, _getuid());
}

API int pkgmgrinfo_appinfo_get_usr_installed_list_full(
		pkgmgrinfo_app_list_cb app_func, uid_t uid, int flag,
		void *user_data)
{
	int ret;
	pkgmgrinfo_appinfo_filter_h filter;

	if (app_func == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (pkgmgrinfo_appinfo_filter_create(&filter))
		return PMINFO_R_ERROR;

	if (pkgmgrinfo_appinfo_filter_add_bool(filter,
			PMINFO_APPINFO_PROP_APP_DISABLE, false)) {
		pkgmgrinfo_appinfo_filter_destroy(filter);
		return PMINFO_R_ERROR;
	}

	if (pkgmgrinfo_appinfo_filter_add_bool(filter,
			PMINFO_APPINFO_PROP_PKG_DISABLE, false)) {
		pkgmgrinfo_appinfo_filter_destroy(filter);
		return PMINFO_R_ERROR;
	}

	if (pkgmgrinfo_appinfo_filter_add_bool(filter,
			PMINFO_APPINFO_PROP_APP_CHECK_STORAGE, false)) {
		pkgmgrinfo_appinfo_filter_destroy(filter);
		return PMINFO_R_ERROR;
	}

	ret = _appinfo_get_filtered_foreach_appinfo(uid, filter, flag, app_func,
			user_data);

	pkgmgrinfo_appinfo_filter_destroy(filter);

	return ret;
}

API int pkgmgrinfo_appinfo_get_installed_list_full(
		pkgmgrinfo_app_list_cb app_func, int flag, void *user_data)
{
	return pkgmgrinfo_appinfo_get_usr_installed_list_full(app_func,
			_getuid(), flag, user_data);
}

API int pkgmgrinfo_appinfo_get_usr_installed_list(
		pkgmgrinfo_app_list_cb app_func, uid_t uid, void *user_data)
{
	int ret;
	pkgmgrinfo_appinfo_filter_h filter;

	if (app_func == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	/* create an empty filter */
	ret = pkgmgrinfo_appinfo_filter_create(&filter);
	if (ret != PMINFO_R_OK)
		return ret;

	if (pkgmgrinfo_appinfo_filter_add_bool(filter,
			PMINFO_APPINFO_PROP_APP_DISABLE, false)) {
		pkgmgrinfo_appinfo_filter_destroy(filter);
		return PMINFO_R_ERROR;
	}

	if (pkgmgrinfo_appinfo_filter_add_bool(filter,
			PMINFO_APPINFO_PROP_PKG_DISABLE, false)) {
		pkgmgrinfo_appinfo_filter_destroy(filter);
		return PMINFO_R_ERROR;
	}

	ret = _appinfo_get_filtered_foreach_appinfo(uid, filter,
			PMINFO_APPINFO_GET_ALL, app_func, user_data);

	pkgmgrinfo_appinfo_filter_destroy(filter);

	return ret;
}

API int pkgmgrinfo_appinfo_get_installed_list(pkgmgrinfo_app_list_cb app_func,
		void *user_data)
{
	return pkgmgrinfo_appinfo_get_usr_installed_list(app_func, _getuid(),
			user_data);
}

API int pkgmgrinfo_appinfo_get_appid(pkgmgrinfo_appinfo_h handle, char **appid)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(appid == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");

	if (info->app_info == NULL || info->app_info->appid == NULL)
		return PMINFO_R_ERROR;
	*appid = (char *)info->app_info->appid;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_pkgname(
		pkgmgrinfo_appinfo_h handle, char **pkg_name)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(pkg_name == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");

	if (info->package == NULL)
		return PMINFO_R_ERROR;

	*pkg_name = (char *)info->package;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_pkgid(pkgmgrinfo_appinfo_h handle, char **pkgid)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(pkgid == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");

	if (info->package == NULL)
		return PMINFO_R_ERROR;

	*pkgid = (char *)info->package;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_pkgtype(
		pkgmgrinfo_appinfo_h handle, char **pkgtype)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(pkgtype == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	*pkgtype = (char *)info->app_info->package_type;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_exec(pkgmgrinfo_appinfo_h handle, char **exec)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(exec == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");

	if (info->app_info == NULL || info->app_info->exec == NULL)
		return PMINFO_R_ERROR;
	*exec = (char *)info->app_info->exec;

	return PMINFO_R_OK;
}


API int pkgmgrinfo_appinfo_get_icon(pkgmgrinfo_appinfo_h handle, char **icon)
{
	icon_x *ptr;
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(icon == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");

	if (info->app_info == NULL)
		return PMINFO_R_ERROR;

	if (info->app_info->icon == NULL) {
		*icon = "";
		return PMINFO_R_OK;
	}

	ptr = (icon_x *)info->app_info->icon->data;
	if (ptr == NULL)
		return PMINFO_R_ERROR;

	if (ptr->text == NULL)
		return PMINFO_R_ERROR;
		else
			*icon = ptr->text;

	return PMINFO_R_OK;
}


API int pkgmgrinfo_appinfo_get_label(pkgmgrinfo_appinfo_h handle, char **label)
{
	label_x *ptr;
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;
	char *lbl = NULL;
	const char *locale;
	GList *tmp;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(label == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");

	if (info->app_info == NULL)
		return PMINFO_R_ERROR;

	locale = info->locale;
	if (locale == NULL)
		locale = DEFAULT_LOCALE;

	for (tmp = info->app_info->label; tmp; tmp = tmp->next) {
		ptr = (label_x *)tmp->data;
		if (ptr == NULL || strcmp(locale, ptr->lang) != 0)
			continue;
		lbl = ptr->text;
		break;
	}

	if (lbl != NULL) {
		*label = lbl;
		return PMINFO_R_OK;
	}

	for (tmp = info->app_info->label; tmp; tmp = tmp->next) {
		ptr = (label_x *)tmp->data;
		if (ptr == NULL || strcmp(DEFAULT_LOCALE, ptr->lang) != 0)
			continue;
		lbl = ptr->text;
		break;
	}

	*label = lbl ? lbl : "";

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_usr_get_localed_label(const char *appid,
		const char *locale, uid_t uid, char **label)
{
	char *val;

	retvm_if(appid == NULL || locale == NULL || label == NULL,
			PMINFO_R_EINVAL, "Argument is NULL");
	val = _appinfo_get_localed_label(appid, locale, uid);
	if (val == NULL)
		return PMINFO_R_ERROR;

	*label = val;
	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_localed_label(
		const char *appid, const char *locale, char **label)
{
	return pkgmgrinfo_appinfo_usr_get_localed_label(
			appid, locale, _getuid(), label);
}

API int pkgmgrinfo_appinfo_get_metadata_value(
		pkgmgrinfo_appinfo_h handle, const char *metadata_key,
		char **metadata_value)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(metadata_key == NULL, PMINFO_R_EINVAL, "metadata_key is NULL");
	retvm_if(metadata_value == NULL, PMINFO_R_EINVAL,
			"metadata_value is NULL");

	GList *list_md = NULL;
	metadata_x *metadata = NULL;
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	list_md = info->app_info->metadata;

	for (; list_md; list_md = list_md->next) {
		metadata = (metadata_x *)list_md->data;
		if (metadata && metadata->key) {
			if (strcasecmp(metadata->key, metadata_key) == 0) {
				if (metadata->value == NULL)
					*metadata_value = "";
				else
					*metadata_value =
							(char *)metadata->value;
				return PMINFO_R_OK;
			}
		}
	}

	return PMINFO_R_EINVAL;
}

static pkgmgrinfo_app_component __appcomponent_convert(const char *comp)
{
	if (strcasecmp(comp, "uiapp") == 0)
		return PMINFO_UI_APP;
	else if (strcasecmp(comp, "svcapp") == 0)
		return PMINFO_SVC_APP;
	else if (strcasecmp(comp, "widgetapp") == 0)
		return PMINFO_WIDGET_APP;
	else if (strcasecmp(comp, "watchapp") == 0)
		return PMINFO_WATCH_APP;
	else if (strcasecmp(comp, "componentbasedapp") == 0)
		return PMINFO_COMPONENT_BASED_APP;
	else
		return -1;
}

static const char *__appcomponent_str(pkgmgrinfo_app_component comp)
{
	switch (comp) {
	case PMINFO_UI_APP:
		return "uiapp";
	case PMINFO_SVC_APP:
		return "svcapp";
	case PMINFO_WIDGET_APP:
		return "widgetapp";
	case PMINFO_WATCH_APP:
		return "watchapp";
	case PMINFO_COMPONENT_BASED_APP:
		return "componentbasedapp";
	default:
		return NULL;
	}
}

API int pkgmgrinfo_appinfo_get_component(
		pkgmgrinfo_appinfo_h handle,
		pkgmgrinfo_app_component *component)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;
	int comp;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(component == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");

	if (info->app_info == NULL)
		return PMINFO_R_ERROR;

	comp = __appcomponent_convert(info->app_info->component);
	if (comp < 0)
		return PMINFO_R_ERROR;

	*component = comp;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_apptype(
		pkgmgrinfo_appinfo_h handle, char **app_type)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(app_type == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");

	if (info->app_info == NULL || info->app_info->type == NULL)
		return PMINFO_R_ERROR;
	*app_type = (char *)info->app_info->type;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_notification_icon(
		pkgmgrinfo_appinfo_h handle, char **icon)
{
	char *val;
	icon_x *ptr;
	GList *tmp;
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL\n");
	retvm_if(icon == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL\n");

	if (info->app_info == NULL)
		return PMINFO_R_ERROR;

	for (tmp = info->app_info->icon; tmp; tmp = tmp->next) {
		ptr = (icon_x *)tmp->data;
		if (ptr == NULL || ptr->section == NULL)
			continue;

		val = (char *)ptr->section;
		if (val && strcmp(val, "notification") == 0) {
			*icon = (char *)ptr->text;
			return PMINFO_R_OK;
		}
	}

	return PMINFO_R_ERROR;
}

API int pkgmgrinfo_appinfo_get_recent_image_type(
		pkgmgrinfo_appinfo_h handle, pkgmgrinfo_app_recentimage *type)
{
	char *val;
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(type == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");

	if (info->app_info == NULL || info->app_info->recentimage == NULL)
		return PMINFO_R_ERROR;

	val = (char *)info->app_info->recentimage;
	if (strcasecmp(val, "capture") == 0)
		*type = PMINFO_RECENTIMAGE_USE_CAPTURE;
	else if (strcasecmp(val, "icon") == 0)
		*type = PMINFO_RECENTIMAGE_USE_ICON;
	else
		*type = PMINFO_RECENTIMAGE_USE_NOTHING;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_preview_image(
		pkgmgrinfo_appinfo_h handle, char **preview_img)
{
	char *val;
	image_x *ptr;
	GList *tmp;
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL\n");
	retvm_if(preview_img == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL\n");

	if (info->app_info == NULL)
		return PMINFO_R_ERROR;

	for (tmp = info->app_info->image; tmp; tmp = tmp->next) {
		ptr = (image_x *)tmp->data;
		if (ptr == NULL || ptr->section == NULL)
			continue;

		val = (char *)ptr->section;
		if (val && strcmp(val, "preview") == 0) {
			*preview_img = (char *)ptr->text;
			return PMINFO_R_OK;
		}
	}

	return PMINFO_R_ERROR;
}

API int pkgmgrinfo_appinfo_get_permission_type(
		pkgmgrinfo_appinfo_h handle,
		pkgmgrinfo_permission_type *permission)
{
	const char *val;
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL\n");
	retvm_if(permission == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL\n");

	val = info->app_info->permission_type;
	if (val == NULL)
		return PMINFO_R_ERROR;

	if (strcmp(val, "signature") == 0)
		*permission = PMINFO_PERMISSION_SIGNATURE;
	else if (strcmp(val, "privilege") == 0)
		*permission = PMINFO_PERMISSION_PRIVILEGE;
	else
		*permission = PMINFO_PERMISSION_NORMAL;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_component_type(
		pkgmgrinfo_appinfo_h handle, char **component_type)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(component_type == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");

	if (info->app_info == NULL || info->app_info->component_type == NULL)
		return PMINFO_R_ERROR;

	*component_type = (char *)info->app_info->component_type;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_hwacceleration(
		pkgmgrinfo_appinfo_h handle,
		pkgmgrinfo_app_hwacceleration *hwacceleration)
{
	char *val;
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(hwacceleration == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");

	if (info->app_info == NULL || info->app_info->hwacceleration == NULL)
		return PMINFO_R_ERROR;

	val = (char *)info->app_info->hwacceleration;
	if (strcasecmp(val, "off") == 0)
		*hwacceleration = PMINFO_HWACCELERATION_OFF;
	else if (strcasecmp(val, "on") == 0)
		*hwacceleration = PMINFO_HWACCELERATION_ON;
	else
		*hwacceleration = PMINFO_HWACCELERATION_DEFAULT;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_screenreader(
		pkgmgrinfo_appinfo_h handle,
		pkgmgrinfo_app_screenreader *screenreader)
{
	char *val;
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(screenreader == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");

	if (info->app_info == NULL || info->app_info->screenreader == NULL)
		return PMINFO_R_ERROR;

	val = (char *)info->app_info->screenreader;
	if (strcasecmp(val, "screenreader-off") == 0)
		*screenreader = PMINFO_SCREENREADER_OFF;
	else if (strcasecmp(val, "screenreader-on") == 0)
		*screenreader = PMINFO_SCREENREADER_ON;
	else
		*screenreader = PMINFO_SCREENREADER_USE_SYSTEM_SETTING;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_effectimage(
		pkgmgrinfo_appinfo_h handle, char **portrait_img,
		char **landscape_img)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(portrait_img == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");
	retvm_if(landscape_img == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");

	if (info->app_info == NULL)
		return PMINFO_R_ERROR;

	if (info->app_info->portraitimg == NULL)
		*portrait_img = "";
	else
		*portrait_img = (char *)info->app_info->portraitimg;

	if (info->app_info->landscapeimg == NULL)
		*landscape_img = "";
	else
		*landscape_img = (char *)info->app_info->landscapeimg;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_effectimage_type(
		pkgmgrinfo_appinfo_h handle, char **effectimage_type)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (handle == NULL || effectimage_type == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (info->app_info == NULL || info->app_info->effectimage_type == NULL)
		return PMINFO_R_ERROR;

	*effectimage_type = (char *)info->app_info->effectimage_type;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_submode_mainid(
		pkgmgrinfo_appinfo_h  handle, char **submode_mainid)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(submode_mainid == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");

	if (info->app_info == NULL)
		return PMINFO_R_ERROR;

	if (info->app_info->submode_mainid == NULL)
		*submode_mainid = "";
	else
		*submode_mainid = (char *)info->app_info->submode_mainid;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_installed_storage_location(
		pkgmgrinfo_appinfo_h handle,
		pkgmgrinfo_installed_storage *storage)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL\n");
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info->app_info && info->app_info->installed_storage) {
		if (strcmp(info->app_info->installed_storage,
					"installed_internal") == 0)
			*storage = PMINFO_INTERNAL_STORAGE;
		else if (strcmp(info->app_info->installed_storage,
				"installed_external") == 0)
			*storage = PMINFO_EXTERNAL_STORAGE;
		else
			return PMINFO_R_ERROR;
	} else {
		return PMINFO_R_ERROR;
	}

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_launch_mode(
		pkgmgrinfo_appinfo_h handle, char **mode)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL\n");
	retvm_if(mode == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL\n");

	if (info->app_info->launch_mode == NULL)
		return PMINFO_R_ERROR;

	*mode = (char *)(info->app_info->launch_mode);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_alias_appid(
		pkgmgrinfo_appinfo_h handle, char **alias_appid)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (handle == NULL || alias_appid == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (info->app_info == NULL || info->app_info->alias_appid == NULL)
		return PMINFO_R_ERROR;

	*alias_appid = (char *)info->app_info->alias_appid;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_effective_appid(
		pkgmgrinfo_appinfo_h handle, char **effective_appid)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (handle == NULL || effective_appid == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (info->app_info == NULL)
		return PMINFO_R_ERROR;

	if (info->app_info->effective_appid == NULL)
		*effective_appid = "";
	else
		*effective_appid = (char *)info->app_info->effective_appid;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_tep_name(
		pkgmgrinfo_appinfo_h handle, char **tep_name)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (handle == NULL || tep_name == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (info->app_info == NULL)
		return PMINFO_R_ERROR;

	if (info->app_info->tep_name == NULL)
		*tep_name = "";
	else
		*tep_name = (char *)info->app_info->tep_name;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_zip_mount_file(
		pkgmgrinfo_appinfo_h handle, char **zip_mount_file)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (handle == NULL || zip_mount_file == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (info->app_info == NULL)
		return PMINFO_R_ERROR;

	if (info->app_info->zip_mount_file == NULL)
		*zip_mount_file = "";
	else
		*zip_mount_file = (char *)info->app_info->zip_mount_file;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_root_path(
		pkgmgrinfo_appinfo_h handle, char **root_path)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (handle == NULL || root_path == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (info->app_info == NULL || info->app_info->root_path == NULL)
		return PMINFO_R_ERROR;

	*root_path = (char *)info->app_info->root_path;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_api_version(
		pkgmgrinfo_appinfo_h handle, char **api_version)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (handle == NULL || api_version == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (info->app_info == NULL || info->app_info->api_version == NULL)
		return PMINFO_R_ERROR;

	*api_version = (char *)info->app_info->api_version;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_installed_time(
		pkgmgrinfo_appinfo_h handle, int *installed_time)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (handle == NULL || installed_time == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (info->app_info == NULL ||
			info->app_info->package_installed_time == NULL)
		return PMINFO_R_ERROR;

	*installed_time = atoi(info->app_info->package_installed_time);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_usr_get_datacontrol_info(const char *providerid,
		const char *type, uid_t uid, char **appid, char **access)
{
	int ret;

	if (providerid == NULL || type == NULL || appid == NULL ||
			access == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	ret = _appinfo_get_datacontrol_info(
			providerid, type, uid, appid, access);
	/* FIXME: It should return PMINFO_R_ENOENT but to keep previous
	 * implementation, return PMINFO_R_ERROR. This should be
	 * modified later...
	 */
	if (ret == PMINFO_R_ENOENT) {
		LOGE("no datacontrol info of %s", providerid);
		ret = PMINFO_R_ERROR;
	}

	return ret;
}

API int pkgmgrinfo_appinfo_get_datacontrol_info(const char *providerid,
		const char *type, char **appid, char **access)
{
	return pkgmgrinfo_appinfo_usr_get_datacontrol_info(providerid,
			type, _getuid(), appid, access);
}

API int pkgmgrinfo_appinfo_usr_get_datacontrol_appid(const char *providerid,
		uid_t uid, char **appid)
{
	int ret;

	if (providerid == NULL || appid == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	ret = _appinfo_get_datacontrol_appid(providerid, uid, appid);
	/* FIXME: It should return PMINFO_R_ENOENT but to keep previous
	 * implementation, return PMINFO_R_ERROR. This should be
	 * modified later...
	 */
	if (ret == PMINFO_R_ENOENT) {
		LOGE("no datacontrol appid of %s", providerid);
		ret = PMINFO_R_ERROR;
	}

	return ret;
}

API int pkgmgrinfo_appinfo_get_datacontrol_appid(
		const char *providerid, char **appid)
{
	return pkgmgrinfo_appinfo_usr_get_datacontrol_appid(
				providerid, _getuid(), appid);
}

API int pkgmgrinfo_appinfo_usr_get_datacontrol_trusted_info(
		const char *providerid, const char *type, uid_t uid,
		char **appid, bool *is_trusted)
{
	int ret;
	char *trusted = NULL;

	if (providerid == NULL || type == NULL || appid == NULL ||
			is_trusted == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	ret = _appinfo_get_datacontrol_trusted_info(providerid, type, uid,
			appid, &trusted);

	/* FIXME: It should return PMINFO_R_ENOENT but to keep previous
	 * implementation, return PMINFO_R_ERROR. This should be
	 * modified later...
	 */
	if (ret == PMINFO_R_ENOENT) {
		LOGE("no datacontrol trusted info of %s", providerid);
		ret = PMINFO_R_ERROR;
	}
	*is_trusted = _get_bool_value(trusted);
	free(trusted);

	return ret;
}

API int pkgmgrinfo_appinfo_get_datacontrol_trsuted_info(const char *providerid,
		const char *type, char **appid, bool *is_trusted)
{
	return pkgmgrinfo_appinfo_usr_get_datacontrol_trusted_info(providerid,
			type, _getuid(), appid, is_trusted);
}

API int pkgmgrinfo_appinfo_usr_foreach_datacontrol_privileges(
		const char *providerid, const char *type,
		pkgmgrinfo_pkg_privilege_list_cb privilege_func,
		void *user_data, uid_t uid)
{
	int ret;
	int count = 0;
	GList *list = NULL;
	GList *tmp = NULL;

	if (providerid == NULL || type == NULL || privilege_func == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	ret = _appinfo_get_datacontrol_privileges(providerid, type, uid, &list);
	if (ret == PMINFO_R_ERROR) {
		g_list_free_full(list, free);
		return ret;
	}

	for (tmp = list; tmp != NULL; tmp = g_list_next(tmp)) {
		count++;
		ret = privilege_func((char *)tmp->data, user_data);
		if (ret < 0)
			break;
	}

	g_list_free_full(list, free);
	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_datacontrol_privileges(
		const char *providerid, const char *type,
		pkgmgrinfo_pkg_privilege_list_cb privilege_func,
		void *user_data)
{
	return pkgmgrinfo_appinfo_usr_foreach_datacontrol_privileges(
			providerid, type, privilege_func, user_data, _getuid());
}

API int pkgmgrinfo_appinfo_get_support_mode(
		pkgmgrinfo_appinfo_h  handle, int *support_mode)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(support_mode == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");

	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info->app_info->support_mode)
		*support_mode = atoi(info->app_info->support_mode);
	else
		*support_mode = 0;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_category(pkgmgrinfo_appinfo_h handle,
		pkgmgrinfo_app_category_list_cb category_func, void *user_data)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(category_func == NULL, PMINFO_R_EINVAL,
			"Callback function is NULL");
	int ret = -1;
	const char *category;
	GList *tmp;
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info->app_info == NULL)
		return PMINFO_R_ERROR;

	for (tmp = info->app_info->category; tmp; tmp = tmp->next) {
		category = (const char *)tmp->data;
		if (category) {
			ret = category_func(category, user_data);
			if (ret < 0)
				break;
		}
	}
	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_metadata(pkgmgrinfo_appinfo_h handle,
		pkgmgrinfo_app_metadata_list_cb metadata_func, void *user_data)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(metadata_func == NULL, PMINFO_R_EINVAL,
			"Callback function is NULL");
	int ret = -1;
	metadata_x *ptr;
	GList *tmp;
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info->app_info == NULL)
		return PMINFO_R_ERROR;

	for (tmp = info->app_info->metadata; tmp; tmp = tmp->next) {
		ptr = (metadata_x *)tmp->data;
		if (ptr == NULL)
			continue;
		if (ptr->key) {
			ret = metadata_func(ptr->key, ptr->value ?
					ptr->value : "", user_data);
			if (ret < 0)
				break;
		}
	}
	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_usr_foreach_appcontrol_privileges(const char *appid,
		const char *operation,
		pkgmgrinfo_pkg_privilege_list_cb privilege_func,
		void *user_data, uid_t uid)
{
	int ret;
	GList *privilege_list = NULL;
	GList *tmp_list;

	if (appid == NULL || operation == NULL || privilege_func == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	ret = _appinfo_get_appcontrol_privileges(appid, operation, uid,
			&privilege_list);
	if (ret == PMINFO_R_ENOENT) {
		return PMINFO_R_OK;
	} else if (ret != PMINFO_R_OK) {
		g_list_free_full(privilege_list, free);
		return ret;
	}

	for (tmp_list = privilege_list; tmp_list != NULL;
			tmp_list = g_list_next(tmp_list)) {
		ret = privilege_func((char *)tmp_list->data, user_data);
		if (ret != 0)
			break;
	}

	g_list_free_full(privilege_list, free);
	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_appcontrol_privileges(const char *appid,
		const char *operation,
		pkgmgrinfo_pkg_privilege_list_cb privilege_func,
		void *user_data)
{
	return pkgmgrinfo_appinfo_usr_foreach_appcontrol_privileges(appid,
			operation, privilege_func, user_data, _getuid());
}

API int pkgmgrinfo_appinfo_foreach_appcontrol(pkgmgrinfo_appinfo_h handle,
		pkgmgrinfo_app_control_list_cb appcontrol_func, void *user_data)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(appcontrol_func == NULL, PMINFO_R_EINVAL,
			"Callback function is NULL");
	int ret;
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;
	appcontrol_x *appcontrol;
	GList *tmp;

	if (info->app_info == NULL)
		return PMINFO_R_ERROR;

	for (tmp = info->app_info->appcontrol; tmp; tmp = tmp->next) {
		appcontrol = (appcontrol_x *)tmp->data;
		if (appcontrol == NULL || !strcasecmp(
				appcontrol->visibility, "remote-only"))
			continue;
		ret = appcontrol_func(appcontrol->operation,
				appcontrol->uri, appcontrol->mime, user_data);
		if (ret < 0)
			break;
	}

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_remote_appcontrol(
		pkgmgrinfo_appinfo_h handle,
		pkgmgrinfo_app_control_list_cb appcontrol_func, void *user_data)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(appcontrol_func == NULL, PMINFO_R_EINVAL,
			"Callback function is NULL");
	int ret;
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;
	appcontrol_x *appcontrol;
	GList *tmp;

	if (info->app_info == NULL)
		return PMINFO_R_ERROR;

	for (tmp = info->app_info->appcontrol; tmp; tmp = tmp->next) {
		appcontrol = (appcontrol_x *)tmp->data;
		if (appcontrol == NULL || !strcasecmp(
				appcontrol->visibility, "local-only"))
			continue;
		ret = appcontrol_func(appcontrol->operation, appcontrol->uri,
				appcontrol->mime, user_data);
		if (ret < 0)
			break;
	}

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_background_category(
		pkgmgrinfo_appinfo_h handle,
		pkgmgrinfo_app_background_category_list_cb category_func,
		void *user_data)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;
	GList *tmp;
	char *category;

	if (handle == NULL || category_func == NULL || info->app_info == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	for (tmp = info->app_info->background_category; tmp; tmp = tmp->next) {
		category = (char *)tmp->data;
		if (category == NULL)
			continue;

		if (category_func(category, user_data) < 0)
			break;
	}

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_splash_screen(pkgmgrinfo_appinfo_h handle,
		pkgmgrinfo_app_splash_screen_list_cb splash_screen_func,
		void *user_data)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;
	splashscreen_x *splashscreen;
	GList *tmp;
	int ret;

	if (info == NULL || info->app_info == NULL
			|| splash_screen_func == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	for (tmp = info->app_info->splashscreens; tmp; tmp = tmp->next) {
		splashscreen = (splashscreen_x *)tmp->data;
		if (splashscreen == NULL)
			continue;
		ret = splash_screen_func(splashscreen->src,
				splashscreen->type,
				splashscreen->orientation,
				splashscreen->indicatordisplay,
				splashscreen->operation,
				splashscreen->color_depth,
				user_data);
		if (ret < 0)
			break;
	}

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_res_control(pkgmgrinfo_appinfo_h handle,
		pkgmgrinfo_app_res_control_list_cb res_control_func,
		void *user_data)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(res_control_func == NULL, PMINFO_R_EINVAL,
			"Callback function is NULL");
	int ret = -1;
	res_control_x *res_control;
	GList *tmp;
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info->app_info == NULL)
		return PMINFO_R_ERROR;

	for (tmp = info->app_info->res_control; tmp; tmp = tmp->next) {
		res_control = (res_control_x *)tmp->data;
		if (res_control == NULL)
			continue;
		ret = res_control_func(res_control->res_type,
				res_control->min_res_version,
				res_control->max_res_version,
				res_control->auto_close,
				user_data);
		if (ret < 0)
			break;
	}
	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_nodisplay(
		pkgmgrinfo_appinfo_h handle, bool *nodisplay)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(nodisplay == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info->app_info == NULL || info->app_info->nodisplay == NULL)
		return PMINFO_R_ERROR;

	*nodisplay = _get_bool_value(info->app_info->nodisplay);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_multiple(
		pkgmgrinfo_appinfo_h handle, bool *multiple)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(multiple == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info->app_info == NULL || info->app_info->multiple == NULL)
		return PMINFO_R_ERROR;

	*multiple = _get_bool_value(info->app_info->multiple);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_indicator_display_allowed(
		pkgmgrinfo_appinfo_h handle, bool *indicator_disp)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(indicator_disp == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info->app_info == NULL || info->app_info->indicatordisplay == NULL)
		return PMINFO_R_ERROR;

	*indicator_disp = _get_bool_value(info->app_info->indicatordisplay);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_taskmanage(
		pkgmgrinfo_appinfo_h  handle, bool *taskmanage)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(taskmanage == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info->app_info == NULL || info->app_info->taskmanage == NULL)
		return PMINFO_R_ERROR;

	*taskmanage = _get_bool_value(info->app_info->taskmanage);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_enabled(
		pkgmgrinfo_appinfo_h  handle, bool *enabled)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(enabled == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info->app_info == NULL || info->app_info->is_disabled == NULL)
		return PMINFO_R_ERROR;

	*enabled = !_get_bool_value(info->app_info->is_disabled);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_onboot(
		pkgmgrinfo_appinfo_h  handle, bool *onboot)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(onboot == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info->app_info == NULL || info->app_info->onboot == NULL)
		return PMINFO_R_ERROR;

	*onboot = _get_bool_value(info->app_info->onboot);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_autorestart(
		pkgmgrinfo_appinfo_h  handle, bool *autorestart)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(autorestart == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info->app_info == NULL || info->app_info->autorestart == NULL)
		return PMINFO_R_ERROR;

	*autorestart = _get_bool_value(info->app_info->autorestart);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_mainapp(
		pkgmgrinfo_appinfo_h  handle, bool *mainapp)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(mainapp == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info->app_info == NULL || info->app_info->mainapp == NULL)
		return PMINFO_R_ERROR;

	*mainapp = _get_bool_value(info->app_info->mainapp);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_preload(
		pkgmgrinfo_appinfo_h handle, bool *preload)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL\n");
	retvm_if(preload == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL\n");
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info->app_info == NULL || info->app_info->preload == NULL)
		return PMINFO_R_ERROR;

	*preload = _get_bool_value(info->app_info->preload);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_submode(
		pkgmgrinfo_appinfo_h handle, bool *submode)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL\n");
	retvm_if(submode == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL\n");
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info->app_info == NULL || info->app_info->submode == NULL)
		return PMINFO_R_ERROR;

	*submode = _get_bool_value(info->app_info->submode);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_process_pool(
		pkgmgrinfo_appinfo_h handle, bool *process_pool)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (handle == NULL || process_pool == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (info->app_info == NULL)
		return PMINFO_R_ERROR;

	*process_pool = _get_bool_value(info->app_info->process_pool);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_category_exist(
		pkgmgrinfo_appinfo_h handle, const char *category, bool *exist)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(category == NULL, PMINFO_R_EINVAL, "category is NULL");
	retvm_if(exist == NULL, PMINFO_R_EINVAL, "exist is NULL");

	const char *val;
	GList *tmp;
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info->app_info == NULL)
		return PMINFO_R_ERROR;

	*exist = 0;
	for (tmp = info->app_info->category; tmp; tmp = tmp->next) {
		val = (const char *)tmp->data;
		if (val == NULL)
			continue;
		if (strcasecmp(val, category) == 0) {
			*exist = 1;
			break;
		}
	}

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_ui_gadget(pkgmgrinfo_appinfo_h handle,
		bool *ui_gadget)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info == NULL || info->app_info == NULL || ui_gadget == NULL) {
		_LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}
	if (info->app_info->ui_gadget == NULL)
		info->app_info->ui_gadget = strdup("false");

	*ui_gadget = _get_bool_value(info->app_info->ui_gadget);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_support_disable(pkgmgrinfo_appinfo_h handle,
		bool *support_disable)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info == NULL || info->app_info == NULL || support_disable == NULL) {
		_LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	*support_disable = _get_bool_value(info->app_info->support_disable);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_removable(pkgmgrinfo_appinfo_h handle,
		bool *removable)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info == NULL || info->app_info == NULL || removable == NULL) {
		_LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	*removable = _get_bool_value(info->app_info->removable);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_system(pkgmgrinfo_appinfo_h handle, bool *system)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info == NULL || info->app_info == NULL || system == NULL) {
		_LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	*system = _get_bool_value(info->app_info->package_system);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_disabled(
		pkgmgrinfo_appinfo_h handle, bool *disabled)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(disabled == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL");
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info->app_info == NULL || info->app_info->is_disabled == NULL)
		return PMINFO_R_ERROR;

	*disabled = _get_bool_value(info->app_info->is_disabled);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_global(pkgmgrinfo_appinfo_h handle, bool *global)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL\n");
	retvm_if(global == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL\n");

	if (info->app_info == NULL || info->app_info->for_all_users == NULL)
		return PMINFO_R_ERROR;

	*global = _get_bool_value(info->app_info->for_all_users);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_splash_screen_display(
		pkgmgrinfo_appinfo_h handle, bool *splash_screen_display)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info == NULL || splash_screen_display == NULL) {
		_LOGE("Invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (info->app_info == NULL ||
			info->app_info->splash_screen_display == NULL)
		return PMINFO_R_ERROR;

	*splash_screen_display =
			_get_bool_value(info->app_info->splash_screen_display);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_setup_appid(
		pkgmgrinfo_appinfo_h handle, char **setup_appid)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info == NULL || setup_appid == NULL) {
		_LOGE("Invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (info->app_info == NULL || info->app_info->setup_appid == NULL)
		return PMINFO_R_ERROR;

	*setup_appid = info->app_info->setup_appid;
	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_is_support_ambient(pkgmgrinfo_appinfo_h handle,
		bool *support_ambient)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info == NULL || support_ambient == NULL) {
		_LOGE("Invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (info->app_info == NULL || info->app_info->support_ambient == NULL)
		return PMINFO_R_ERROR;

	*support_ambient = _get_bool_value(info->app_info->support_ambient);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_get_light_user_switch_mode(
		pkgmgrinfo_appinfo_h handle, char **mode)
{
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	if (info == NULL || mode == NULL) {
		_LOGE("Invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (info->app_info == NULL || info->app_info->light_user_switch_mode == NULL)
		return PMINFO_R_ERROR;

	*mode = info->app_info->light_user_switch_mode;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_destroy_appinfo(pkgmgrinfo_appinfo_h handle)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	__cleanup_appinfo(info);
	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_filter_create(pkgmgrinfo_appinfo_filter_h *handle)
{
	return pkgmgrinfo_pkginfo_filter_create(handle);
}

API int pkgmgrinfo_appinfo_filter_destroy(pkgmgrinfo_appinfo_filter_h handle)
{
	return pkgmgrinfo_pkginfo_filter_destroy(handle);
}

static gint __compare_func(gconstpointer data1, gconstpointer data2)
{
	pkgmgrinfo_node_x *node1 = (pkgmgrinfo_node_x *)data1;
	pkgmgrinfo_node_x *node2 = (pkgmgrinfo_node_x *)data2;

	if (node1->prop == node2->prop)
		return 0;
	else if (node1->prop > node2->prop)
		return 1;
	else
		return -1;
}

API int pkgmgrinfo_appinfo_filter_add_int(pkgmgrinfo_appinfo_filter_h handle,
				const char *property, const int value)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL,
			"Filter handle input parameter is NULL\n");
	retvm_if(property == NULL, PMINFO_R_EINVAL,
			"Filter handle input parameter is NULL\n");
	char buf[PKG_VALUE_STRING_LEN_MAX] = {'\0'};
	char *val = NULL;
	GSList *link = NULL;
	int prop = -1;

	prop = _pminfo_appinfo_convert_to_prop_int(property);
	if (prop < E_PMINFO_APPINFO_PROP_APP_MIN_INT ||
		prop > E_PMINFO_APPINFO_PROP_APP_MAX_INT) {
		_LOGE("Invalid Integer Property\n");
		return PMINFO_R_EINVAL;
	}
	pkgmgrinfo_filter_x *filter = (pkgmgrinfo_filter_x *)handle;
	pkgmgrinfo_node_x *node = (pkgmgrinfo_node_x *)calloc(1,
			sizeof(pkgmgrinfo_node_x));
	if (node == NULL) {
		_LOGE("Out of Memory!!!\n");
		return PMINFO_R_ERROR;
	}
	snprintf(buf, PKG_VALUE_STRING_LEN_MAX - 1, "%d", value);
	val = strndup(buf, PKG_VALUE_STRING_LEN_MAX - 1);
	if (val == NULL) {
		_LOGE("Out of Memory\n");
		free(node);
		node = NULL;
		return PMINFO_R_ERROR;
	}
	node->prop = prop;
	node->value = val;

	/*
	 * If API is called multiple times for same property,
	 * we should override the previous values.
	 * Last value set will be used for filtering.
	 */
	link = g_slist_find_custom(filter->list,
			(gconstpointer)node, __compare_func);
	if (link) {
		_pkgmgrinfo_node_destroy(link->data);
		filter->list = g_slist_delete_link(filter->list, link);
	}
	filter->list = g_slist_append(filter->list, (gpointer)node);
	return PMINFO_R_OK;

}

API int pkgmgrinfo_appinfo_filter_add_bool(pkgmgrinfo_appinfo_filter_h handle,
				const char *property, const bool value)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL,
			"Filter handle input parameter is NULL\n");
	retvm_if(property == NULL, PMINFO_R_EINVAL,
			"Filter handle input parameter is NULL\n");
	char *val = NULL;
	GSList *link = NULL;
	int prop = -1;

	prop = _pminfo_appinfo_convert_to_prop_bool(property);
	if (prop < E_PMINFO_APPINFO_PROP_APP_MIN_BOOL ||
		prop > E_PMINFO_APPINFO_PROP_APP_MAX_BOOL) {
		_LOGE("Invalid Boolean Property\n");
		return PMINFO_R_EINVAL;
	}
	pkgmgrinfo_filter_x *filter = (pkgmgrinfo_filter_x *)handle;
	pkgmgrinfo_node_x *node = (pkgmgrinfo_node_x *)calloc(1,
			sizeof(pkgmgrinfo_node_x));
	if (node == NULL) {
		_LOGE("Out of Memory!!!\n");
		return PMINFO_R_ERROR;
	}
	if (value)
		val = strndup("true", 4);
	else
		val = strndup("false", 5);
	if (val == NULL) {
		_LOGE("Out of Memory\n");
		free(node);
		node = NULL;
		return PMINFO_R_ERROR;
	}
	node->prop = prop;
	node->value = val;
	/*
	 * If API is called multiple times for same property,
	 * we should override the previous values.
	 * Last value set will be used for filtering.
	 */
	link = g_slist_find_custom(filter->list,
			(gconstpointer)node, __compare_func);
	if (link) {
		_pkgmgrinfo_node_destroy(link->data);
		filter->list = g_slist_delete_link(filter->list, link);
	}
	filter->list = g_slist_append(filter->list, (gpointer)node);
	return PMINFO_R_OK;

}

API int pkgmgrinfo_appinfo_filter_add_string(pkgmgrinfo_appinfo_filter_h handle,
				const char *property, const char *value)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL,
			"Filter handle input parameter is NULL\n");
	retvm_if(property == NULL, PMINFO_R_EINVAL,
			"Filter handle input parameter is NULL\n");
	retvm_if(value == NULL, PMINFO_R_EINVAL,
			"Filter handle input parameter is NULL\n");
	char *val = NULL;
	pkgmgrinfo_node_x *ptr = NULL;
	char prev[PKG_STRING_LEN_MAX] = {'\0'};
	char temp[PKG_STRING_LEN_MAX] = {'\0'};
	GSList *link = NULL;
	int prop = -1;
	int ret;

	prop = _pminfo_appinfo_convert_to_prop_str(property);
	if (prop < E_PMINFO_APPINFO_PROP_APP_MIN_STR ||
		prop > E_PMINFO_APPINFO_PROP_APP_MAX_STR) {
		_LOGE("Invalid String Property\n");
		return PMINFO_R_EINVAL;
	}
	pkgmgrinfo_filter_x *filter = (pkgmgrinfo_filter_x *)handle;
	pkgmgrinfo_node_x *node = (pkgmgrinfo_node_x *)calloc(1,
			sizeof(pkgmgrinfo_node_x));
	if (node == NULL) {
		_LOGE("Out of Memory!!!\n");
		return PMINFO_R_ERROR;
	}
	node->prop = prop;
	switch (prop) {
	case E_PMINFO_APPINFO_PROP_APP_COMPONENT:
		node->value = strdup(value);
		link = g_slist_find_custom(filter->list,
				(gconstpointer)node, __compare_func);
		if (link) {
			_pkgmgrinfo_node_destroy(link->data);
			filter->list = g_slist_delete_link(filter->list, link);
		}
		filter->list = g_slist_append(filter->list, (gpointer)node);
		break;
	case E_PMINFO_APPINFO_PROP_APP_CATEGORY:
		val = (char *)calloc(1, PKG_STRING_LEN_MAX);
		if (val == NULL) {
			_LOGE("Out of Memory\n");
			free(node);
			node = NULL;
			return PMINFO_R_ERROR;
		}
		link = g_slist_find_custom(filter->list,
				(gconstpointer)node, __compare_func);
		if (link) {
			ptr = (pkgmgrinfo_node_x *)link->data;
			strncpy(prev, ptr->value, PKG_STRING_LEN_MAX - 1);
			_LOGI("Previous value is %s\n", prev);
			_pkgmgrinfo_node_destroy(ptr);
			filter->list = g_slist_delete_link(filter->list, link);
			ret = snprintf(temp, PKG_STRING_LEN_MAX - 1,
					"%s,%s", prev, value);
			if (ret < 0 || ret > PKG_STRING_LEN_MAX - 1) {
				_LOGE("snprintf fail\n");
				free(node);
				free(val);
				return PMINFO_R_ERROR;
			}
			strncpy(val, temp, PKG_STRING_LEN_MAX);
			_LOGI("New value is %s\n", val);
			node->value = val;
			filter->list = g_slist_append(
					filter->list, (gpointer)node);
			memset(temp, '\0', PKG_STRING_LEN_MAX);
		} else {
			snprintf(temp, PKG_STRING_LEN_MAX - 1, "%s", value);
			strncpy(val, temp, PKG_STRING_LEN_MAX);
			_LOGI("First value is %s\n", val);
			node->value = val;
			filter->list = g_slist_append(
					filter->list, (gpointer)node);
			memset(temp, '\0', PKG_STRING_LEN_MAX);
		}
		break;
	default:
		node->value = strndup(value, PKG_STRING_LEN_MAX - 1);
		link = g_slist_find_custom(filter->list,
				(gconstpointer)node, __compare_func);
		if (link) {
			_pkgmgrinfo_node_destroy(link->data);
			filter->list = g_slist_delete_link(filter->list, link);
		}
		filter->list = g_slist_append(filter->list, (gpointer)node);
		break;
	}
	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_usr_filter_count(
		pkgmgrinfo_appinfo_filter_h handle, int *count, uid_t uid)
{
	GHashTable *list;
	int ret;
	int query_count;
	pkgmgrinfo_filter_x *filter;

	if (handle == NULL || count == NULL) {
		_LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	filter = (pkgmgrinfo_filter_x *)handle;
	list = g_hash_table_new_full(g_str_hash, g_str_equal, NULL,
			__free_applications);
	if (list == NULL)
		return PMINFO_R_ERROR;

	if (__check_disable_filter_exist(
			handle, E_APPINFO_DISABLE_TYPE_APP) == false) {
		if (pkgmgrinfo_appinfo_filter_add_bool(handle,
				PMINFO_APPINFO_PROP_APP_DISABLE, false)) {
			g_hash_table_destroy(list);
			return PMINFO_R_ERROR;
		}
	}

	if (__check_disable_filter_exist(
			handle, E_APPINFO_DISABLE_TYPE_PKG) == false) {
		if (pkgmgrinfo_appinfo_filter_add_bool(handle,
				PMINFO_APPINFO_PROP_PKG_DISABLE, false)) {
			g_hash_table_destroy(list);
			return PMINFO_R_ERROR;
		}
	}

	ret = _appinfo_get_applications(uid, filter, 0, list);
	query_count = g_hash_table_size(list);
	g_hash_table_destroy(list);
	if (ret == PMINFO_R_ERROR)
		return ret;

	*count = query_count;
	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_filter_count(
		pkgmgrinfo_appinfo_filter_h handle, int *count)
{
	return pkgmgrinfo_appinfo_usr_filter_count(handle, count, _getuid());
}

API int pkgmgrinfo_appinfo_usr_filter_foreach_appinfo(
		pkgmgrinfo_appinfo_filter_h handle,
		pkgmgrinfo_app_list_cb app_cb, void *user_data, uid_t uid)
{
	if (handle == NULL || app_cb == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (__check_disable_filter_exist(
			handle, E_APPINFO_DISABLE_TYPE_APP) == false) {
		if (pkgmgrinfo_appinfo_filter_add_bool(handle,
				PMINFO_APPINFO_PROP_APP_DISABLE, false))
			return PMINFO_R_ERROR;
	}

	if (__check_disable_filter_exist(
			handle, E_APPINFO_DISABLE_TYPE_PKG) == false) {
		if (pkgmgrinfo_appinfo_filter_add_bool(handle,
				PMINFO_APPINFO_PROP_PKG_DISABLE, false))
			return PMINFO_R_ERROR;
	}

	return _appinfo_get_filtered_foreach_appinfo(uid,
			handle, PMINFO_APPINFO_GET_ALL, app_cb, user_data);
}

API int pkgmgrinfo_appinfo_filter_foreach_appinfo(
		pkgmgrinfo_appinfo_filter_h handle,
		pkgmgrinfo_app_list_cb app_cb, void *user_data)
{
	return pkgmgrinfo_appinfo_usr_filter_foreach_appinfo(
			handle, app_cb, user_data, _getuid());
}

API int pkgmgrinfo_appinfo_metadata_filter_create(
		pkgmgrinfo_appinfo_metadata_filter_h *handle)
{
	return pkgmgrinfo_pkginfo_filter_create(handle);
}

API int pkgmgrinfo_appinfo_metadata_filter_destroy(
		pkgmgrinfo_appinfo_metadata_filter_h handle)
{
	return pkgmgrinfo_pkginfo_filter_destroy(handle);
}

API int pkgmgrinfo_appinfo_metadata_filter_add(
		pkgmgrinfo_appinfo_metadata_filter_h handle,
		const char *key, const char *value)
{
	pkgmgrinfo_filter_x *filter = (pkgmgrinfo_filter_x *)handle;
	pkgmgrinfo_metadata_node_x *node;

	/* value can be NULL.
	 * In that case all apps with specified key should be displayed
	 */
	if (key == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	node = calloc(1, sizeof(pkgmgrinfo_metadata_node_x));
	if (node == NULL) {
		LOGE("out of memory");
		return PMINFO_R_ERROR;
	}

	node->key = strdup(key);
	if (value && strlen(value))
		node->value = strdup(value);

	filter->list_metadata = g_slist_append(filter->list_metadata,
			(gpointer)node);

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_usr_metadata_filter_foreach(
		pkgmgrinfo_appinfo_metadata_filter_h handle,
		pkgmgrinfo_app_list_cb app_cb, void *user_data, uid_t uid)
{
	if (handle == NULL || app_cb == NULL) {
		LOGE("invalid parameter");
		return PMINFO_R_EINVAL;
	}

	pkgmgrinfo_filter_x *filter = (pkgmgrinfo_filter_x *)handle;

	if (pkgmgrinfo_appinfo_filter_add_bool(filter,
			PMINFO_APPINFO_PROP_APP_DISABLE, false))
		return PMINFO_R_ERROR;

	if (pkgmgrinfo_appinfo_filter_add_bool(filter,
			PMINFO_APPINFO_PROP_PKG_DISABLE, false))
		return PMINFO_R_ERROR;

	return _appinfo_get_filtered_foreach_appinfo(uid, handle,
			PMINFO_APPINFO_GET_ALL, app_cb,
			user_data);
}

API int pkgmgrinfo_appinfo_metadata_filter_foreach(
		pkgmgrinfo_appinfo_metadata_filter_h handle,
		pkgmgrinfo_app_list_cb app_cb, void *user_data)
{
	return pkgmgrinfo_appinfo_usr_metadata_filter_foreach(handle, app_cb,
			user_data, _getuid());
}

API int pkgmgrinfo_appinfo_is_guestmode_visibility(
		pkgmgrinfo_appinfo_h handle, bool *status)
{
	const char *val;
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;

	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL\n");
	retvm_if(status == NULL, PMINFO_R_EINVAL,
			"Argument supplied to hold return value is NULL\n");

	val = info->app_info->guestmode_visibility;
	*status = _get_bool_value(val);
	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_appcontrol_v2(pkgmgrinfo_appinfo_h handle,
		pkgmgrinfo_app_control_list_cb_v2 appcontrol_func,
		void *user_data)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(appcontrol_func == NULL,
			PMINFO_R_EINVAL, "Callback function is NULL");
	int ret;
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;
	appcontrol_x *appcontrol;
	GList *tmp;

	if (info->app_info == NULL)
		return PMINFO_R_ERROR;

	for (tmp = info->app_info->appcontrol; tmp; tmp = tmp->next) {
		appcontrol = (appcontrol_x *)tmp->data;
		if (appcontrol == NULL ||
				!strcasecmp(appcontrol->visibility,
						"remote-only"))
			continue;
		ret = appcontrol_func(appcontrol->operation, appcontrol->uri,
				appcontrol->mime, appcontrol->id, user_data);
		if (ret < 0)
			break;
	}

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_remote_appcontrol_v2(
		pkgmgrinfo_appinfo_h handle,
		pkgmgrinfo_app_control_list_cb_v2 appcontrol_func,
		void *user_data)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(appcontrol_func == NULL,
			PMINFO_R_EINVAL, "Callback function is NULL");
	int ret;
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;
	appcontrol_x *appcontrol;
	GList *tmp;

	if (info->app_info == NULL)
		return PMINFO_R_ERROR;

	for (tmp = info->app_info->appcontrol; tmp; tmp = tmp->next) {
		appcontrol = (appcontrol_x *)tmp->data;
		if (appcontrol == NULL ||
				!strcasecmp(appcontrol->visibility,
						"local-only"))
			continue;
		ret = appcontrol_func(appcontrol->operation, appcontrol->uri,
				appcontrol->mime, appcontrol->id, user_data);
		if (ret < 0)
			break;
	}

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_appcontrol_v3(pkgmgrinfo_appinfo_h handle,
		pkgmgrinfo_app_control_list_cb_v3 appcontrol_func,
		void *user_data)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(appcontrol_func == NULL,
			PMINFO_R_EINVAL, "Callback function is NULL");
	int ret;
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;
	appcontrol_x *appcontrol;
	GList *tmp;

	if (info->app_info == NULL)
		return PMINFO_R_ERROR;

	for (tmp = info->app_info->appcontrol; tmp; tmp = tmp->next) {
		appcontrol = (appcontrol_x *)tmp->data;
		if (appcontrol == NULL ||
				!strcasecmp(appcontrol->visibility,
						"remote-only"))
			continue;
		ret = appcontrol_func(appcontrol, user_data);
		if (ret < 0)
			break;
	}

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_foreach_remote_appcontrol_v3(
		pkgmgrinfo_appinfo_h handle,
		pkgmgrinfo_app_control_list_cb_v3 appcontrol_func,
		void *user_data)
{
	retvm_if(handle == NULL, PMINFO_R_EINVAL, "appinfo handle is NULL");
	retvm_if(appcontrol_func == NULL,
			PMINFO_R_EINVAL, "Callback function is NULL");
	int ret;
	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;
	appcontrol_x *appcontrol;
	GList *tmp;

	if (info->app_info == NULL)
		return PMINFO_R_ERROR;

	for (tmp = info->app_info->appcontrol; tmp; tmp = tmp->next) {
		appcontrol = (appcontrol_x *)tmp->data;
		if (appcontrol == NULL ||
				!strcasecmp(appcontrol->visibility,
						"local-only"))
			continue;
		ret = appcontrol_func(appcontrol, user_data);
		if (ret < 0)
			break;
	}

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_appcontrol_get_operation(
		pkgmgrinfo_appinfo_app_control_h handle,
		const char **operation) {
	appcontrol_x *app_control = (appcontrol_x *)handle;

	if (app_control == NULL || operation == NULL) {
		_LOGE("Invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (app_control->operation == NULL)
		return PMINFO_R_ENOENT;
	*operation = app_control->operation;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_appcontrol_get_uri(
		pkgmgrinfo_appinfo_app_control_h handle,
		const char **uri) {
	appcontrol_x *app_control = (appcontrol_x *)handle;

	if (app_control == NULL || uri == NULL) {
		_LOGE("Invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (app_control->uri == NULL)
		return PMINFO_R_ENOENT;
	*uri = app_control->uri;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_appcontrol_get_mime(
		pkgmgrinfo_appinfo_app_control_h handle,
		const char **mime) {
	appcontrol_x *app_control = (appcontrol_x *)handle;

	if (app_control == NULL || mime == NULL) {
		_LOGE("Invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (app_control->mime == NULL)
		return PMINFO_R_ENOENT;
	*mime = app_control->mime;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_appcontrol_get_id(
		pkgmgrinfo_appinfo_app_control_h handle,
		const char **id) {
	appcontrol_x *app_control = (appcontrol_x *)handle;

	if (app_control == NULL || id == NULL) {
		_LOGE("Invalid parameter");
		return PMINFO_R_EINVAL;
	}

	if (app_control->id == NULL)
		return PMINFO_R_ENOENT;
	*id = app_control->id;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_appcontrol_foreach_privilege(
		pkgmgrinfo_appinfo_app_control_h handle,
		pkgmgrinfo_pkg_privilege_list_cb privilege_func,
		void *user_data) {
	int ret;
	GList *tmp_list;
	appcontrol_x *app_control = (appcontrol_x *)handle;

	if (app_control == NULL || privilege_func == NULL) {
		_LOGE("Invalid parameter");
		return PMINFO_R_EINVAL;
	}

	for (tmp_list = app_control->privileges; tmp_list != NULL;
			tmp_list = g_list_next(tmp_list)) {
		ret = privilege_func((char *)tmp_list->data, user_data);
		if (ret != 0)
			break;
	}

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_to_parcel(pkgmgrinfo_appinfo_h handle, parcel_h* parcel)
{
	parcel_h result = NULL;
	int ret;

	if (parcel_create(&result) != PARCEL_ERROR_NONE) {
		_LOGE("parcel_create fail");
		return PMINFO_R_ERROR;
	}

	pkgmgr_appinfo_x *info = (pkgmgr_appinfo_x *)handle;
	ret = _write_application_to_parcel(info->app_info, result);
	if (ret != PMINFO_R_OK) {
		_LOGE("_write_application_to_parcel fail, %d", ret);
		parcel_destroy(result);
		return ret;
	}

	ret = parcel_write_int32(result, (int32_t)info->app_component);
	if (ret != PARCEL_ERROR_NONE) {
		_LOGE("Failed to write uid");
		parcel_destroy(result);
		return PMINFO_R_ERROR;
	}

	*parcel = result;

	return PMINFO_R_OK;
}

API int pkgmgrinfo_appinfo_from_parcel(parcel_h parcel, pkgmgrinfo_appinfo_h* handle)
{
	pkgmgr_appinfo_x *info;
	application_x* app;
	int ret;
	int32_t app_component;

	info = calloc(1, sizeof(pkgmgr_appinfo_x));
	if (info == NULL) {
		_LOGE("out of memory");
		return PMINFO_R_ERROR;
	}

	ret = _read_application_from_parcel(parcel, &info->app_info);
	if (ret != PMINFO_R_OK) {
		_LOGE("_read_application_from_parcel fail, %d", ret);
		__cleanup_appinfo(info);
		return ret;
	}

	info->locale = strdup(info->app_info->locale);
	if (info->locale == NULL) {
		_LOGE("Out of memory");
		__cleanup_appinfo(info);
		return PMINFO_R_ERROR;
	}

	info->package = strdup(info->app_info->package);
	if (!info->package) {
		_LOGE("out of memory");
		__cleanup_appinfo(info);
		return PMINFO_R_ERROR;
	}

	ret = parcel_read_int32(parcel, &app_component);
	if (ret != PARCEL_ERROR_NONE) {
		_LOGE("Failed to read app component");
		__cleanup_appinfo(info);
		return PMINFO_R_ERROR;
	}
	info->app_component = app_component;

	*handle = info;

	return PMINFO_R_OK;
}
