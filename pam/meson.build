deps = [
  dependency('json-c'),
  dependency('cotp'),
]
executable('eta-totp-helper', ['totp.c'],  dependencies: deps, install: true, install_dir: '/usr/libexec')

# -fPIC required
links = ['-lpam', '-lpam_misc', '-shared']

# executable file
executable('pam_totp.so', ['pam.c'], link_args: links, install: true, install_dir:  get_option('libdir') / 'security')
