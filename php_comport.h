/* comport extension for PHP */

#ifndef PHP_COMPORT_H
# define PHP_COMPORT_H

extern zend_module_entry comport_module_entry;
# define phpext_comport_ptr &comport_module_entry

# define PHP_COMPORT_VERSION "0.4.0"

# if defined(ZTS) && defined(COMPILE_DL_COMPORT)
ZEND_TSRMLS_CACHE_EXTERN()
# endif

#endif	/* PHP_COMPORT_H */
