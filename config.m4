PHP_ARG_ENABLE(comport, whether to enable comport support,
[  --enable-comport          Enable comport support], no)

if test "$PHP_COMPORT" != "no"; then
  AC_DEFINE(HAVE_COMPORT, 1, [ Have comport support ])
  PHP_NEW_EXTENSION(comport, comport.c, $ext_shared)
fi
