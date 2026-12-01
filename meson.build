project(
    'gtkhash',
    'c',
    version: '2.0',
    meson_version: '>=0.61',  # Ubuntu 22.04 LTS
    license: 'GPL-2.0-or-later',
    default_options: [
        'b_lto=true',
        'b_pie=true',
        'buildtype=debugoptimized',
        'c_std=c17',
        'warning_level=2',
    ],
)

gnome = import('gnome')
i18n = import('i18n')

################################################################################
# Project configuration

package_name = 'GtkHash'
application_id = 'org.gtkhash.gtkhash'

build_gtkhash = get_option('build-gtkhash')
enable_appstream = get_option('appstream')

config = configuration_data()
config.set_quoted('APPLICATION_ID', application_id)
config.set_quoted('G_LOG_DOMAIN', package_name)
config.set_quoted('PACKAGE', meson.project_name())
config.set_quoted('PACKAGE_NAME', package_name)
config.set_quoted('PACKAGE_STRING', package_name + ' ' + meson.project_version())
config.set_quoted('VERSION', meson.project_version())

gettext_package = meson.project_name()
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('LOCALEDIR', get_option('prefix') / get_option('localedir'))

data_config = configuration_data()
data_config.set('VERSION', meson.project_version())

news_file = files('NEWS')

meson.add_devenv({'G_ENABLE_DIAGNOSTIC': '1', 'G_MESSAGES_DEBUG': package_name})

################################################################################
# Compiler options

cc = meson.get_compiler('c')

assert(get_option('warning_level').to_int() >= 2)

compiler_options = [
    '-fno-common',
    '-fvisibility=hidden',
    '-Wbad-function-cast',
    '-Wcast-align',
    '-Werror=implicit-function-declaration',
    '-Wfloat-equal',
    '-Wformat-nonliteral',
    '-Wformat-security',
    '-Wformat-signedness',
    '-Wformat',
    '-Wlogical-op',
    '-Wmissing-declarations',
    '-Wmissing-noreturn',
    '-Wno-parentheses-equality',
    '-Wredundant-decls',
    '-Wshadow',
    '-Wswitch-default',
    '-Wundef',
    '-Wwrite-strings',
]
compiler_options = cc.get_supported_arguments(compiler_options)
add_project_arguments(compiler_options, language: 'c')
add_project_link_arguments(compiler_options, language: 'c')

################################################################################
# Dependencies

no_dep = dependency('', required: false)

gio = dependency('gio-2.0', version: '>=2.68')
glib = dependency('glib-2.0', version: '>=2.68')

#######################################
# Hash libraries

##### BLAKE2
blake2 = get_option('blake2') ? dependency('libb2') : no_dep
config.set10('ENABLE_BLAKE2', get_option('blake2'))

##### BLAKE3
blake3 = get_option('blake3') ? dependency('libblake3') : no_dep
config.set10('ENABLE_BLAKE3', get_option('blake3'))

##### GCrypt
libgcrypt = get_option('gcrypt') ? dependency('libgcrypt', version: '>=1.6.0') : no_dep
config.set10('ENABLE_GCRYPT', get_option('gcrypt'))
config.set_quoted('HASH_LIB_GCRYPT_MIN_VER', '1.6.0')
detected_gcrypt_functions = []
if cc.has_header_symbol('gcrypt.h', 'GCRY_MD_BLAKE2B_512')
    detected_gcrypt_functions += ['BLAKE2b', 'BLAKE2s']
endif
if cc.has_header_symbol('gcrypt.h', 'GCRY_MD_SHA3_512')
    detected_gcrypt_functions += ['SHA3-224', 'SHA3-256', 'SHA3-384', 'SHA3-512']
endif
if cc.has_header_symbol('gcrypt.h', 'GCRY_MD_SM3')
    detected_gcrypt_functions += ['SM3']
endif
if cc.has_header_symbol('gcrypt.h', 'GCRY_MD_STRIBOG512')
    detected_gcrypt_functions += ['STREEBOG256', 'STREEBOG512']
endif

##### Libcrypto (openssl)
libcrypto = get_option('libcrypto') ? dependency('libcrypto', version: '>=1.1') : no_dep
config.set10('ENABLE_LIBCRYPTO', get_option('libcrypto'))

##### MbedTLS
mbedtls = get_option('mbedtls') ? cc.find_library('mbedcrypto', has_headers: 'mbedtls/md.h') : no_dep
config.set10('ENABLE_MBEDTLS', get_option('mbedtls'))
detected_mbedtls_functions = []
if cc.has_header_symbol('mbedtls/md.h', 'MBEDTLS_MD_CAN_SHA3_512')
    detected_mbedtls_functions += ['SHA3-224', 'SHA3-256', 'SHA3-384', 'SHA3-512']
endif

##### Nettle
nettle = get_option('nettle') ? dependency('nettle') : no_dep
config.set10('ENABLE_NETTLE', nettle.found())
detected_nettle_functions = []
if cc.has_header('nettle/sm3.h')
    detected_nettle_functions += ['SM3']
    config.set10('HAVE_NETTLE_SM3_H', true)
endif
if cc.has_header('nettle/streebog.h')
    detected_nettle_functions += ['STREEBOG256', 'STREEBOG512']
    config.set10('HAVE_NETTLE_STREEBOG_H', true)
endif

##### xxHash
xxhash = get_option('xxhash') ? dependency('libxxhash', version: '>=0.8.0') : no_dep
config.set10('ENABLE_XXHASH', xxhash.found())

##### Zlib
zlib = get_option('zlib') ? dependency('zlib') : no_dep
config.set10('ENABLE_ZLIB', zlib.found())

#######################################
# File manager extensions

build_caja = get_option('build-caja')
if build_caja
    caja = dependency('libcaja-extension')
    caja_extension_dir = caja.get_variable('extensiondir')
endif

build_nautilus = get_option('build-nautilus')
if build_nautilus
    nautilus = dependency('libnautilus-extension-4')
    nautilus_extension_dir = nautilus.get_variable('extensiondir')
endif

build_nemo = get_option('build-nemo')
if build_nemo
    nemo = dependency('libnemo-extension')
    nemo_extension_dir = nemo.get_variable('extensiondir')
endif

build_thunar = get_option('build-thunar')
if build_thunar
    thunar = dependency('thunarx-3')
    thunar_extension_dir = thunar.get_variable('extensionsdir')
endif

if build_gtkhash or build_caja or build_nemo or build_thunar
    gtk = dependency('gtk+-3.0', version: '>=3.24')
endif

enable_icons = build_gtkhash or build_caja
enable_extensions = build_caja or build_nautilus or build_nemo or build_thunar
enable_schemas = build_gtkhash or enable_extensions

add_project_arguments('-DHAVE_CONFIG_H', language: 'c')
root_include = include_directories('.')
src_include = include_directories('src')
configure_file(
    output: 'config.h',
    configuration: config,
)

summary(
    {
        'gtkhash': '@0@'.format(build_gtkhash),
        'gtkhash-caja': '@0@'.format(build_caja),
        'gtkhash-nautilus': '@0@'.format(build_nautilus),
        'gtkhash-nemo': '@0@'.format(build_nemo),
        'gtkhash-thunar': '@0@'.format(build_thunar),
    },
    section: 'Interfaces',
)

################################################################################
# List available hash functions

hash_functions = [
    'ADLER32',
    'BLAKE2b',
    'BLAKE2s',
    'BLAKE2bp',
    'BLAKE2sp',
    'BLAKE3',
    'CRC32',
    'GOST94',
    'MD2',
    'MD4',
    'MD5',
    'MDC2',
    'RIPEMD160',
    'SHA1',
    'SHA224',
    'SHA256',
    'SHA384',
    'SHA512',
    'SHA3-224',
    'SHA3-256',
    'SHA3-384',
    'SHA3-512',
    'SM3',
    'STREEBOG256',
    'STREEBOG512',
    'TIGER',
    'WHIRLPOOL',
    'XXH32',
    'XXH64',
    'XXH3',
    'XXH128',
]

gcrypt_funcs = detected_gcrypt_functions + [
    'CRC32',
    'GOST94',
    'MD4',
    'MD5',
    'RIPEMD160',
    'SHA1',
    'SHA224',
    'SHA256',
    'SHA384',
    'SHA512',
    'TIGER',
    'WHIRLPOOL',
]

libcrypto_funcs = [
    'BLAKE2b',
    'BLAKE2s',
    'MD2',
    'MD4',
    'MD5',
    'MDC2',
    'RIPEMD160',
    'SHA1',
    'SHA224',
    'SHA256',
    'SHA384',
    'SHA512',
    'SHA3-224',
    'SHA3-256',
    'SHA3-384',
    'SHA3-512',
    'SM3',
    'WHIRLPOOL',
]

mbedtls_funcs = detected_mbedtls_functions + [
    'MD5',
    'RIPEMD160',
    'SHA1',
    'SHA224',
    'SHA256',
    'SHA384',
    'SHA512',
]

nettle_funcs = detected_nettle_functions + [
    'GOST94',
    'MD2',
    'MD4',
    'MD5',
    'RIPEMD160',
    'SHA1',
    'SHA224',
    'SHA256',
    'SHA384',
    'SHA512',
    'SHA3-224',
    'SHA3-256',
    'SHA3-384',
    'SHA3-512',
]

# Matches preferred order from src/hash/hash-lib.c
hash_libs = {
    'blake3': ['BLAKE3'],
    'xxhash': ['XXH32', 'XXH64', 'XXH3', 'XXH128'],
    'gcrypt': gcrypt_funcs,
    'blake2': ['BLAKE2b', 'BLAKE2s', 'BLAKE2bp', 'BLAKE2sp'],
    'libcrypto': libcrypto_funcs,
    'mbedtls': mbedtls_funcs,
    'nettle': nettle_funcs,
    'zlib': ['ADLER32', 'CRC32'],
    'glib': ['MD5', 'SHA1', 'SHA256', 'SHA384', 'SHA512'],
}

functions_provided = {'Hash Function': 'Preferred Implementation'}
foreach function : hash_functions
    provide = []
    foreach lib, functions : hash_libs
        lib_enabled = (lib == 'glib') or (config.get('ENABLE_' + lib.to_upper()) == 1)
        if lib_enabled and functions.contains(function)
            provide += lib
        endif
    endforeach
    functions_provided += {function: ', '.join(provide)}
endforeach

summary(functions_provided, section: 'Libraries')

###############################################################################

subdir('po')
subdir('data')
subdir('src')
subdir('tests')

# .gitattributes `export-ignore` would break `github:gtkhash/gtkhash` flake references
meson.add_dist_script(
    find_program('sh'),
    '-c',
    'rm -vf -- "${MESON_DIST_ROOT}"/flake.nix "${MESON_DIST_ROOT}"/flake.lock',
)

if meson.version().version_compare('>=0.64')
    gnome.post_install(
        glib_compile_schemas: enable_schemas,
        gtk_update_icon_cache: enable_icons,
        update_desktop_database: build_gtkhash,
        update_mime_database: build_gtkhash,
    )
else
    gnome.post_install(
        glib_compile_schemas: enable_schemas,
        gtk_update_icon_cache: enable_icons,
        update_desktop_database: build_gtkhash,
    )
endif
