project('lilac-term', 'c',
  version : '0.4.0',
  license : 'BSD-3-Clause',
  default_options : ['c_std=c11', 'warning_level=2'])

gtk_dep = dependency('gtk+-3.0', version : '>= 3.22')
vte_dep = dependency('vte-2.91', version : '>= 0.52')
thread_dep = dependency('threads')

executable('lilac-term',
  sources : [
    'src/main.c',
    'src/connect_dialog.c',
    'src/serial.c',
    'src/tcp.c',
    'src/fd_session.c',
    'src/hostlist.c',
    'src/config.c',
  ],
  dependencies : [gtk_dep, vte_dep, thread_dep],
  install : true)

install_data('data/lilac-term.desktop',
  install_dir : get_option('datadir') / 'applications')
install_data('data/lilac-term.svg',
  install_dir : get_option('datadir') / 'icons/hicolor/scalable/apps')
