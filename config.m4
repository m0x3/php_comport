dnl config.m4 for extension comport

PHP_ARG_ENABLE(comport, whether to enable comport support,
[  --enable-comport          Enable comport support], no)

if test "$PHP_COMPORT" != "no"; then
  dnl The extension uses the Windows serial API (windows.h), official Windows builds
  dnl are produced with config.w32; this branch only makes sense for Windows targets.
  case "$host_alias" in
    *mingw*|*cygwin*) ;;
    *) AC_MSG_ERROR([comport is supported on Windows only]) ;;
  esac

  AC_DEFINE(HAVE_COMPORT, 1, [ Have comport support ])
  PHP_ADD_LIBRARY(setupapi, 1, COMPORT_SHARED_LIBADD)
  PHP_ADD_LIBRARY(advapi32, 1, COMPORT_SHARED_LIBADD)
  PHP_SUBST(COMPORT_SHARED_LIBADD)
  PHP_NEW_EXTENSION(comport, comport.c, $ext_shared)
fi
