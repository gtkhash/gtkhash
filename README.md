[![Build Status](https://github.com/gtkhash/gtkhash/actions/workflows/build.yml/badge.svg)](https://github.com/gtkhash/gtkhash/actions/workflows/build.yml)
[![Flake Status](https://github.com/gtkhash/gtkhash/actions/workflows/flake.yml/badge.svg)](https://github.com/gtkhash/gtkhash/actions/workflows/flake.yml)
[![Test Coverage](https://codecov.io/gh/gtkhash/gtkhash/branch/master/graph/badge.svg)](https://app.codecov.io/gh/gtkhash/gtkhash)
[![Translations](https://hosted.weblate.org/widgets/gtkhash/-/svg-badge.svg)](https://hosted.weblate.org/engage/gtkhash/)

GtkHash
=======
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="screenshots/gtkhash-screenshot-dark.png">
  <img src="screenshots/gtkhash-screenshot-light.png" alt="GtkHash main window">
</picture>

GtkHash is a desktop utility for computing and verifying file checksums.
Most well-known hash functions are supported, including MD5, SHA1, SHA256, SHA512, SHA3 and BLAKE2.

Features
--------
* Checksum file verification (sha256sum, sfv)
* Multi-threaded hashing
* Remote file access using GIO/GVfs
* File manager integration
* Drag-and-drop support
* Device file hashing (e.g. /dev/cdrom)
* Keyed hash functions (HMAC)

File Manager Extensions
-----------------------
The file manager extensions add a Checksums tab to the file properties dialog in:
* Cinnamon - Nemo
* GNOME - Files/Nautilus (basic features only)
* MATE - Caja
* Xfce - Thunar

Install
-------
<a href="https://flathub.org/en/apps/org.gtkhash.gtkhash"><img src="https://flathub.org/api/badge?svg" alt="Flathub" height="50"/></a>
<a href="https://snapcraft.io/gtkhash"><img src="https://snapcraft.io/en/dark/install.svg" alt="Snap Store" height="50"/></a>

[![Packages](https://repology.org/badge/vertical-allrepos/gtkhash.svg?exclude_unsupported=1&columns=2)](https://repology.org/project/gtkhash/versions)

Building from Source
--------------------
Dependencies:
* GTK 3 (>= 3.24)
* GLib (>= 2.68)

Optional dependencies:
* libblake3 (default)
* Libgcrypt (default)
* OpenSSL
* Nettle
* Sodium
* libb2 (default)
* Mbed TLS
* libxxhash (default)
* zlib (default)

To compile and run using meson:
```
meson setup _build
meson compile -C _build
meson devenv -C _build src/gtkhash
```
See `meson configure _build` for the full list of build options.

Translations
------------
![Translation Status](https://hosted.weblate.org/widget/gtkhash/multi-auto.svg)

If you would like to contribute a translation, the easiest way is by using
Weblate:

https://hosted.weblate.org/engage/gtkhash/

Alternatively, updated .po files can be submitted as a Pull Request or Issue on
GitHub:

https://github.com/gtkhash/gtkhash

Copying
-------
This program is free software: you can redistribute it and/or modify it under the terms of the GNU
General Public License as published by the Free Software Foundation, either version 2 of the
License, or (at your option) any later version.

See [COPYING](COPYING) and [COPYING.OpenSSL](COPYING.OpenSSL).
