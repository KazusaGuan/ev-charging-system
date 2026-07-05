project('ev-charging-system', 'c',
  version: '0.1.0',
  default_options: ['c_std=c11', 'warning_level=2'])

gtk4_dep = dependency('gtk4', version: '>=4.0')

# Phase 1 conditional compilation flag
add_project_arguments('-DPHASE1_ONLY', language: 'c')

src_dir = 'src'

sources = files(
  src_dir / 'main.c',
  src_dir / 'app.c',
  src_dir / 'appwin.c',
  src_dir / 'login.c',
  src_dir / 'dashboard.c',
  src_dir / 'vehicle.c',
  src_dir / 'communication.c',
  src_dir / 'database.c',
)

executable('ev-charging-system',
           sources,
           dependencies: [gtk4_dep],
           include_directories: include_directories(src_dir),
           win_subsystem: 'windows')

# Tests subproject
if get_option('build_tests')
  subdir('tests')
endif