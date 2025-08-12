#include <stdlib.h>

#include "pkgmgrinfo_basic.h"

#ifndef API
#define API __attribute__((visibility("default")))
#endif

static void __ps_free_metadata(gpointer data) {
  auto metadata = reinterpret_cast<metadata_x*>(data);
  if (metadata == nullptr)
    return;
  if (metadata->key)
    free(metadata->key);
  if (metadata->value)
    free(metadata->value);
  free(metadata);
}

static void __ps_free_permission(gpointer data) {
  auto permission = reinterpret_cast<permission_x*>(data);
  if (permission == nullptr)
    return;
  if (permission->type)
    free(permission->type);
  if (permission->value)
    free(permission->value);
  free(permission);
}

static void __ps_free_icon(gpointer data) {
  auto icon = reinterpret_cast<icon_x*>(data);

  if (icon == nullptr)
    return;
  if (icon->text)
    free(icon->text);
  if (icon->lang)
    free(icon->lang);
  if (icon->section)
    free(icon->section);
  if (icon->size)
    free(icon->size);
  if (icon->resolution)
    free(icon->resolution);
  if (icon->dpi)
    free(icon->dpi);
  free(icon);
}

static void __ps_free_image(gpointer data) {
  auto image = reinterpret_cast<image_x*>(data);
  if (image == nullptr)
    return;
  if (image->text)
    free(image->text);
  if (image->lang)
    free(image->lang);
  if (image->section)
    free(image->section);
  free(image);
}

static void __ps_free_notification(gpointer data) {
  auto notification = reinterpret_cast<notification_x*>(data);
  if (notification == nullptr)
    return;
  if (notification->text)
    free(notification->text);
  if (notification->name)
    free(notification->name);
  free(notification);
}

static void __ps_free_compatibility(gpointer data) {
  auto compatibility = reinterpret_cast<compatibility_x*>(data);
  if (compatibility == nullptr)
    return;
  if (compatibility->text)
    free(compatibility->text);
  if (compatibility->name)
    free(compatibility->name);
  free(compatibility);
}

static void __ps_free_plugin_info(gpointer data) {
  auto plugin = reinterpret_cast<plugin_x*>(data);
  if (plugin == nullptr)
    return;
  if (plugin->pkgid)
    free(plugin->pkgid);
  if (plugin->appid)
    free(plugin->appid);
  if (plugin->plugin_type)
    free(plugin->plugin_type);
  if (plugin->plugin_name)
    free(plugin->plugin_name);
  free(plugin);
}

static void __ps_free_res_allowed_packages(gpointer data) {
  auto allowed_package = reinterpret_cast<res_allowed_package_x*>(data);
  if (allowed_package == nullptr)
    return;
  g_list_free_full(allowed_package->required_privileges, free);
  free(allowed_package->allowed_package);
  free(allowed_package);
}

static void __ps_free_appcontrol(gpointer data) {
  auto appcontrol = reinterpret_cast<appcontrol_x*>(data);
  if (appcontrol == nullptr)
    return;
  /*Free Operation*/
  if (appcontrol->operation)
    free(appcontrol->operation);
  /*Free Uri*/
  if (appcontrol->uri)
    free(appcontrol->uri);
  /*Free Mime*/
  if (appcontrol->mime)
    free(appcontrol->mime);
  /*Free Visibility*/
  if (appcontrol->visibility)
    free(appcontrol->visibility);
  /*Free Id*/
  if (appcontrol->id)
    free(appcontrol->id);
  /*Free Privileges*/
  if (appcontrol->privileges)
    g_list_free_full(appcontrol->privileges, free);
  free(appcontrol);
}

static void __ps_free_define(gpointer data) {
  auto define = reinterpret_cast<define_x*>(data);
  if (define == nullptr)
    return;
  if (define->path)
    free(define->path);
  /*Free Request*/
  g_list_free_full(define->request, free);
  /*Free Allowed*/
  g_list_free_full(define->allowed, free);
  free(define);
}

static void __ps_free_datashare(gpointer data) {
  auto datashare = reinterpret_cast<datashare_x*>(data);
  if (datashare == nullptr)
    return;
  /*Free Define*/
  g_list_free_full(datashare->define, __ps_free_define);
  /*Free Request*/
  g_list_free_full(datashare->request, free);
  free(datashare);
}

static void __ps_free_label(gpointer data) {
  auto label = reinterpret_cast<label_x*>(data);
  if (label == nullptr)
    return;
  if (label->name)
    free(label->name);
  if (label->text)
    free(label->text);
  if (label->lang)
    free(label->lang);
  free(label);
}

static void __ps_free_author(gpointer data) {
  auto author = reinterpret_cast<author_x*>(data);
  if (author == nullptr)
    return;
  if (author->email)
    free(author->email);
  if (author->text)
    free(author->text);
  if (author->href)
    free(author->href);
  if (author->lang)
    free(author->lang);
  free(author);
}

static void __ps_free_description(gpointer data) {
  auto description = reinterpret_cast<description_x*>(data);
  if (description == nullptr)
    return;
  if (description->name)
    free(description->name);
  if (description->text)
    free(description->text);
  if (description->lang)
    free(description->lang);
  free(description);
}

static void __ps_free_license(gpointer data) {
  auto license = reinterpret_cast<license_x*>(data);
  if (license == nullptr)
    return;
  if (license->text)
    free(license->text);
  if (license->lang)
    free(license->lang);
  free(license);
}

static void __ps_free_splashscreen(gpointer data) {
  auto splashscreen = reinterpret_cast<splashscreen_x*>(data);
  if (splashscreen == nullptr)
    return;
  if (splashscreen->src)
    free(splashscreen->src);
  if (splashscreen->type)
    free(splashscreen->type);
  if (splashscreen->dpi)
    free(splashscreen->dpi);
  if (splashscreen->orientation)
    free(splashscreen->orientation);
  if (splashscreen->indicatordisplay)
    free(splashscreen->indicatordisplay);
  if (splashscreen->operation)
    free(splashscreen->operation);
  if (splashscreen->color_depth)
    free(splashscreen->color_depth);
  free(splashscreen);
}

static void __ps_free_privilege(gpointer data) {
  auto privilege = reinterpret_cast<privilege_x*>(data);
  if (privilege == nullptr)
    return;
  if (privilege->type)
    free(privilege->type);
  if (privilege->value)
    free(privilege->value);
  free(privilege);
}

static void __ps_free_appdefined_privilege(gpointer data) {
  auto privilege = reinterpret_cast<appdefined_privilege_x*>(data);
  if (privilege == nullptr)
    return;
  if (privilege->type)
    free(privilege->type);
  if (privilege->value)
    free(privilege->value);
  if (privilege->license)
    free(privilege->license);
  free(privilege);
}

static void __ps_free_datacontrol(gpointer data) {
  auto datacontrol = reinterpret_cast<datacontrol_x*>(data);
  if (datacontrol == nullptr)
    return;
  if (datacontrol->providerid)
    free(datacontrol->providerid);
  if (datacontrol->access)
    free(datacontrol->access);
  if (datacontrol->type)
    free(datacontrol->type);
  if (datacontrol->trusted)
    free(datacontrol->trusted);
  if (datacontrol->privileges)
    g_list_free_full(datacontrol->privileges, free);
  free(datacontrol);
}

static void __ps_free_dependency(gpointer data) {
  auto dependency = reinterpret_cast<dependency_x*>(data);
  if (dependency == nullptr)
    return;
  if (dependency->pkgid)
    free(dependency->pkgid);
  if (dependency->depends_on)
    free(dependency->depends_on);
  if (dependency->type)
    free(dependency->type);
  if (dependency->required_version)
    free(dependency->required_version);
  free(dependency);
}

static void __ps_free_res_control(gpointer data) {
  auto res_control = reinterpret_cast<res_control_x*>(data);
  if (res_control == nullptr)
    return;
  free(res_control->res_type);
  free(res_control->min_res_version);
  free(res_control->max_res_version);
  free(res_control->auto_close);
  free(res_control);
}

static void __ps_free_application(gpointer data) {
  auto application = reinterpret_cast<application_x*>(data);
  if (application == nullptr)
    return;

  if (application->appid)
    free(application->appid);
  if (application->component)
    free(application->component);
  if (application->exec)
    free(application->exec);
  if (application->nodisplay)
    free(application->nodisplay);
  if (application->type)
    free(application->type);
  if (application->onboot)
    free(application->onboot);
  if (application->multiple)
    free(application->multiple);
  if (application->autorestart)
    free(application->autorestart);
  if (application->taskmanage)
    free(application->taskmanage);
  if (application->categories)
    free(application->categories);
  if (application->extraid)
    free(application->extraid);
  if (application->hwacceleration)
    free(application->hwacceleration);
  if (application->screenreader)
    free(application->screenreader);
  if (application->mainapp)
    free(application->mainapp);
  if (application->recentimage)
    free(application->recentimage);
  if (application->launchcondition)
    free(application->launchcondition);
  if (application->indicatordisplay)
    free(application->indicatordisplay);
  if (application->portraitimg)
    free(application->portraitimg);
  if (application->landscapeimg)
    free(application->landscapeimg);
  if (application->guestmode_visibility)
    free(application->guestmode_visibility);
  if (application->permission_type)
    free(application->permission_type);
  if (application->preload)
    free(application->preload);
  if (application->submode)
    free(application->submode);
  if (application->submode_mainid)
    free(application->submode_mainid);
  if (application->process_pool)
    free(application->process_pool);
  if (application->installed_storage)
    free(application->installed_storage);
  if (application->launch_mode)
    free(application->launch_mode);
  if (application->ui_gadget)
    free(application->ui_gadget);
  if (application->component_type)
    free(application->component_type);
  if (application->package)
    free(application->package);
  if (application->support_disable)
    free(application->support_disable);
  if (application->tep_name)
    free(application->tep_name);
  if (application->zip_mount_file)
    free(application->zip_mount_file);
  if (application->root_path)
    free(application->root_path);
  if (application->api_version)
    free(application->api_version);
  if (application->for_all_users)
    free(application->for_all_users);
  if (application->effective_appid)
    free(application->effective_appid);
  if (application->is_disabled)
    free(application->is_disabled);
  if (application->splash_screen_display)
    free(application->splash_screen_display);
  if (application->effectimage_type)
    free(application->effectimage_type);
  if (application->package_type)
    free(application->package_type);
  if (application->support_ambient)
    free(application->support_ambient);
  if (application->alias_appid)
    free(application->alias_appid);
  if (application->external_path)
    free(application->external_path);
  if (application->package_system)
    free(application->package_system);
  if (application->removable)
    free(application->removable);
  if (application->package_installed_time)
    free(application->package_installed_time);
  if (application->support_mode)
    free(application->support_mode);
  if (application->setup_appid)
    free(application->setup_appid);
  if (application->locale)
    free(application->locale);
  if (application->light_user_switch_mode)
    free(application->light_user_switch_mode);

  /*Free Label*/
  g_list_free_full(application->label, __ps_free_label);
  /*Free Icon*/
  g_list_free_full(application->icon, __ps_free_icon);
  /*Free image*/
  g_list_free_full(application->image, __ps_free_image);
  /*Free AppControl*/
  g_list_free_full(application->appcontrol, __ps_free_appcontrol);
  /*Free Category*/
  g_list_free_full(application->category, free);
  /*Free Metadata*/
  g_list_free_full(application->metadata, __ps_free_metadata);
  /*Free permission*/
  g_list_free_full(application->permission, __ps_free_permission);
  /*Free LaunchConditions*/
  g_list_free_full(application->launchconditions, free);
  /*Free Notification*/
  g_list_free_full(application->notification, __ps_free_notification);
  /*Free DataShare*/
  g_list_free_full(application->datashare, __ps_free_datashare);
  /*Free DataControl*/
  g_list_free_full(application->datacontrol, __ps_free_datacontrol);
  /*Free BackgroundCategory*/
  g_list_free_full(application->background_category, free);
  /*Free SplashScreen*/
  g_list_free_full(application->splashscreens, __ps_free_splashscreen);
  /*Free ResControl*/
  g_list_free_full(application->res_control, __ps_free_res_control);

  free(application);
}

API void pkgmgrinfo_basic_free_application(application_x* application) {
  __ps_free_application(application);
}

API void pkgmgrinfo_basic_free_dependency(dependency_x* dependency) {
  __ps_free_dependency(dependency);
}

API void pkgmgrinfo_basic_free_package(package_x* package) {
  if (package == nullptr)
    return;
  if (package->for_all_users)
    free(package->for_all_users);
  if (package->ns)
    free(package->ns);
  if (package->package)
    free(package->package);
  if (package->version)
    free(package->version);
  if (package->installlocation)
    free(package->installlocation);
  if (package->preload)
    free(package->preload);
  if (package->readonly)
    free(package->readonly);
  if (package->removable)
    free(package->removable);
  if (package->update)
    free(package->update);
  if (package->system)
    free(package->system);
  if (package->type)
    free(package->type);
  if (package->package_size)
    free(package->package_size);
  if (package->installed_time)
    free(package->installed_time);
  if (package->installed_storage)
    free(package->installed_storage);
  if (package->storeclient_id)
    free(package->storeclient_id);
  if (package->mainapp_id)
    free(package->mainapp_id);
  if (package->package_url)
    free(package->package_url);
  if (package->root_path)
    free(package->root_path);
  if (package->csc_path)
    free(package->csc_path);
  if (package->appsetting)
    free(package->appsetting);
  if (package->nodisplay_setting)
    free(package->nodisplay_setting);
  if (package->api_version)
    free(package->api_version);
  if (package->support_disable)
    free(package->support_disable);
  if (package->tep_name)
    free(package->tep_name);
  if (package->zip_mount_file)
    free(package->zip_mount_file);
  if (package->external_path)
    free(package->external_path);
  if (package->support_mode)
    free(package->support_mode);
  if (package->use_system_certs)
    free(package->use_system_certs);
  if (package->locale)
    free(package->locale);
  if (package->res_type)
    free(package->res_type);
  if (package->res_version)
    free(package->res_version);
  if (package->lib)
    free(package->lib);
  if (package->is_disabled)
    free(package->is_disabled);
  if (package->light_user_switch_mode)
    free(package->light_user_switch_mode);
  if (package->first_installed_time)
    free(package->first_installed_time);

  /*Free Icon*/
  g_list_free_full(package->icon, __ps_free_icon);
  /*Free Label*/
  g_list_free_full(package->label, __ps_free_label);
  /*Free Author*/
  g_list_free_full(package->author, __ps_free_author);
  /*Free Description*/
  g_list_free_full(package->description, __ps_free_description);
  /*Free License*/
  g_list_free_full(package->license, __ps_free_license);
  /*Free Privileges*/
  g_list_free_full(package->privileges, __ps_free_privilege);
  /*Free AppDefined Privileges*/
  g_list_free_full(package->appdefined_privileges,
                   __ps_free_appdefined_privilege);
  /*Free Providing AppDefined Privileges*/
  g_list_free_full(package->provides_appdefined_privileges,
                   __ps_free_appdefined_privilege);
  /*Free Application*/
  g_list_free_full(package->application, __ps_free_application);
  /*Free Compatibility*/
  g_list_free_full(package->compatibility, __ps_free_compatibility);
  /*Free Device profiles*/
  g_list_free_full(package->deviceprofile, free);
  /*Free Dependencies*/
  g_list_free_full(package->dependencies, __ps_free_dependency);
  /*Free Plugin execution history*/
  g_list_free_full(package->plugin, __ps_free_plugin_info);
  /*Free resource allowed packages*/
  g_list_free_full(package->res_allowed_packages,
                   __ps_free_res_allowed_packages);
  /*Free Metadata*/
  g_list_free_full(package->metadata, __ps_free_metadata);
  free(package);
}
