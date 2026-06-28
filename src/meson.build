cc = meson.get_compiler('c')

inc = include_directories('..', '../include')

base_sources = [
  'main.c',
  'common/arena.c',
  'common/error.c',
  'common/symbol.c',
  'lexer/lexer.c',
  'parser/parser.c',
  'ast/ast.c',
  'sema/sema.c',
  'ir/ir.c',
  'codegen/codegen.c',
]

hcc_exe = executable('hcc', base_sources,
  include_directories: inc,
  install: false,
)

sources = base_sources + []

enable_holyc = get_option('enable_holyc')
if enable_holyc
  if files('holyc/error.hc').length() > 0
    hc_in = 'holyc/error.hc'
    hc_out = custom_target('error_holyc_c',
      input : hc_in,
      output : 'error_holyc.c',
      command : [hcc_exe, '--emit-c', '@INPUT@', '-o', '@OUTPUT@'],
      depends : hcc_exe,
    )
    sources_no_error = []
    foreach s : sources
      if s != 'common/error.c'
        sources_no_error += s
      endif
    endforeach
    sources = sources_no_error
    sources += hc_out
  else
    warning('enable_holyc = true but holyc/error.hc not found; falling back to common/error.c')
    sources += 'common/error.c'
  endif
else
  sources += 'common/error.c'
endif

hcc = executable('hcc_final', sources,
  include_directories: inc,
  install: true,
)

message('Built with Meson: use `meson setup build` then `meson compile -C build`.')
