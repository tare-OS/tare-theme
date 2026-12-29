# The icon service of Tare Theme: it gives an app's own icon Tare's colours. Build it with
#   meson setup build service && ninja -C build && meson test -C build
project('tare-icons', 'c',
  default_options : ['warning_level=2', 'c_std=gnu11', 'buildtype=debugoptimized'],
  meson_version : '>=1.1.0'
)

cc = meson.get_compiler('c')
# The same picture on every kind of processor: no multiply and add in one step, which rounds another way.
add_project_arguments(cc.get_supported_arguments('-ffp-contract=off'), language : 'c')

glib = dependency('glib-2.0', version : '>= 2.76.0')
libm = cc.find_library('m', required : false)

recolour = static_library('recolour', 'recolour.c', dependencies : [glib, libm])
recolour_dep = declare_dependency(link_with : recolour, dependencies : [glib, libm],
  include_directories : include_directories('.'))

test('recolour', executable('test-recolour', 'tests/test-recolour.c', dependencies : recolour_dep))

gio = dependency('gio-2.0', version : '>= 2.76.0')
rsvg = dependency('librsvg-2.0', version : '>= 2.52.0')
cairo = dependency('cairo')
zlib = dependency('zlib')

picture = static_library('picture', 'picture.c',
  dependencies : [recolour_dep, gio, rsvg, cairo, zlib])
picture_dep = declare_dependency(link_with : picture,
  dependencies : [recolour_dep, gio, rsvg, cairo, zlib])

test('picture', executable('test-picture', 'tests/test-picture.c', dependencies : picture_dep))

tare_icons = executable('tare-icons', 'main.c', 'sync.c',
  c_args : ['-DSHADES="' + get_option('shades') + '"'],
  dependencies : picture_dep,
  install : true,
  install_dir : get_option('libexecdir') / 'tare')

test('command', executable('test-command', 'tests/test-command.c', dependencies : [glib, cairo]),
  env : {'TARE_ICONS' : tare_icons.full_path()}, depends : tare_icons)

test('sync', executable('test-sync', 'tests/test-sync.c', dependencies : [glib, cairo]),
  env : {'TARE_ICONS' : tare_icons.full_path()}, depends : tare_icons)

# What starts it: systemd, for each person, at the start of a session and when an app comes or goes.
# A distribution turns the two units on for everyone.
command = {'command' : get_option('prefix') / get_option('libexecdir') / 'tare' / 'tare-icons'}
units = get_option('prefix') / get_option('systemduserunitdir')
configure_file(input : 'data/tare-icons-sync.service.in', output : 'tare-icons-sync.service',
  configuration : command, install_dir : units)
install_data('data/tare-icons-sync.path', install_dir : units)
