GTK3 Kindle runtime compiled artifacts
======================================

runtime/lib/  compiled shared libraries (armv7 hard-float)
  libcairo.so.2.11802.2    cairo 1.18.2, compiled with cairo-1.18.2-kindle-staticgray.patch
  libpixman-1.so.0.44.2    pixman 0.44.2, compiled from source
  libgtk-3.so.0.2404.20    GTK 3.24.24 (Debian bullseye armhf runtime, prepacked binary)
  ... remaining shared libraries and gdk-pixbuf loaders from the runtime closure
runtime/share/, runtime/etc/  runtime data and fontconfig config
bin/gtk3demo                 compiled demo binary

Built for Kindle Paperwhite 6 (firmware 5.20.3), glibc 2.35, Xorg 8-bit StaticGray.
