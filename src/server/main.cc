/*
 * Copyright (c) 2021 - 2022 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <gio/gio.h>
#include <glib-unix.h>
#include <signal.h>
#include <sys/signalfd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <systemd/sd-daemon.h>
#include <unistd.h>

#include <glib.h>
#include <dlog.h>

#include "daemonizer.hh"
#include "exception.hh"
#include "runner.hh"
#include "pkgmgrinfo_debug.h"

#ifdef LOG_TAG
#undef LOG_TAG
#endif
#define LOG_TAG "PKGMGR_INFO"

namespace {

const uid_t ROOT_UID = 0;

}  // namespace

static GMainLoop *main_loop;
static GIOChannel *channel;
static guint sig_source;
static pkgmgr_server::Runner *runner;

static gboolean __signal_handler(GIOChannel *channel, GIOCondition cond,
                                 gpointer data) {
  struct signalfd_siginfo fdsi;
  ssize_t size;
  int sfd;

  sfd = g_io_channel_unix_get_fd(channel);

  size = read(sfd, &fdsi, sizeof(struct signalfd_siginfo));
  if (size != sizeof(struct signalfd_siginfo)) {
    _LOGE("signal read failed [%d]", errno);
    return TRUE;
  }

  if (fdsi.ssi_signo == SIGTERM) {
    _LOGE("Terminated(SIGTERM)");
    g_main_loop_quit(main_loop);
  } else {
    _LOGE("Unknown SIG[%d] received", fdsi.ssi_signo);
  }

  return TRUE;
}

static int __init_signal_handler(void) {
  sigset_t mask;
  int sfd;
  int ret;

  ret = sigemptyset(&mask);
  if (ret < 0) {
    _LOGE("sigemptyset : %d", errno);
    return -1;
  }

  ret = sigaddset(&mask, SIGTERM);
  if (ret < 0) {
    _LOGE("sigaddset: %d", errno);
    return -1;
  }

  ret = sigprocmask(SIG_BLOCK, &mask, nullptr);
  if (ret < 0) {
    _LOGE("sigprocmask: %d", errno);
    return -1;
  }

  sfd = signalfd(-1, &mask, SFD_NONBLOCK);
  if (sfd < 0) {
    _LOGE("signalfd: %d", errno);
    return -1;
  }

  channel = g_io_channel_unix_new(sfd);
  g_io_channel_set_close_on_unref(channel, TRUE);
  g_io_channel_set_encoding(channel, nullptr, nullptr);
  g_io_channel_set_buffered(channel, FALSE);

  sig_source = g_io_add_watch(channel, G_IO_IN, __signal_handler, nullptr);

  _LOGI("source[%u]", sig_source);

  return 0;
}

static void __finish(void) {
  if (sig_source > 0)
    g_source_remove(sig_source);

  if (channel)
    g_io_channel_unref(channel);

  if (runner)
    delete runner;
}

static bool __pkgmgr_init() {
  if (getuid() == ROOT_UID) {
    pkgmgr_server::Daemonizer daemonizer;
    daemonizer.Daemonize();
  }
  try {
    runner = new pkgmgr_server::Runner(5);
  } catch (const pkgmgr_common::Exception& e) {
    _LOGE("Exception occurs. error=%s", e.what());
    return false;
  }

  sd_notify(0, "READY=1");

  return true;
}

int main() {
  main_loop = g_main_loop_new(nullptr, FALSE);
  if (!main_loop)
    return -1;

  if (!__pkgmgr_init()) {
    _LOGE("Failed to init pkgmgr");
    return -1;
  }

  if (__init_signal_handler() < 0)
    _LOGE("Failed to init signal handler");

  g_main_loop_run(main_loop);

  __finish();

  g_main_loop_unref(main_loop);

  return 0;
}
