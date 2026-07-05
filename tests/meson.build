gtk4_dep = dependency('gtk4', version: '>=4.0')
src_inc = include_directories('../src')

# ── test_csv_helpers ──────────────────────────────────────────

test_csv_exe = executable('test_csv_helpers',
  'test_csv_helpers.c',
  '../src/database.c',
  dependencies: [gtk4_dep],
  include_directories: src_inc,
)

test('csv-helpers', test_csv_exe,
  args: ['--verbose'],
  workdir: meson.current_source_dir())

# ── test_models ───────────────────────────────────────────────

test_models_exe = executable('test_models',
  'test_models.c',
  dependencies: [gtk4_dep],
  include_directories: src_inc,
)

test('models', test_models_exe,
  args: ['--verbose'],
  workdir: meson.current_source_dir())

# ── test_database ─────────────────────────────────────────────

test_db_exe = executable('test_database',
  'test_database.c',
  '../src/database.c',
  dependencies: [gtk4_dep],
  include_directories: src_inc,
)

test('database', test_db_exe,
  args: ['--verbose'],
  workdir: meson.current_source_dir())

# ── test_communication ────────────────────────────────────────

test_comm_exe = executable('test_communication',
  'test_communication.c',
  '../src/database.c',
  '../src/communication.c',
  dependencies: [gtk4_dep],
  include_directories: src_inc,
)

test('communication', test_comm_exe,
  args: ['--verbose'],
  workdir: meson.current_source_dir())