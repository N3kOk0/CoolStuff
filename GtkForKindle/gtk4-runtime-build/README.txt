GTK4 Kindle runtime compiled artifacts
======================================

runtime/lib/  compiled shared libraries (armv7 hard-float)
  libcairo.so.2            cairo 1.18.2, compiled with cairo-1.18.2-kindle-staticgray.patch
  libpixman-1.so.0         pixman 0.44.2, compiled from source
  libgtk-4.so.1            GTK 4.8.3 (Debian bookworm armhf runtime, prepacked binary)
  ... remaining shared libraries and gdk-pixbuf loaders from the runtime closure
runtime/share/, runtime/etc/  runtime data and fontconfig config
bin/gtk4demo                 compiled demo binary

Built for Kindle Paperwhite 6 (firmware 5.20.3), glibc 2.35, Xorg 8-bit StaticGray.
