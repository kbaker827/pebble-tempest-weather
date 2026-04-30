#
# This file is the default set of rules to compile a Pebble project.
#
# Feel free to customize this to your needs.
#

top = '.'
out = 'build'

def options(ctx):
    ctx.load('pebble_sdk')

def configure(ctx):
    ctx.load('pebble_sdk')

def build(ctx):
    ctx.load('pebble_sdk')

    build_worker = os.path.exists('worker_src')
    binaries = []

    cached_env = ctx.env
    for p in ctx.env.TARGET_PLATFORMS:
        ctx.set_env(ctx.all_envs[p])
        ctx.set_group(ctx.env.PLATFORM_NAME)
        app_elf='{}/pebble-app.elf'.format(ctx.env.BUILD_DIR)
        ctx.pebble_build_group(
            build_worker=build_worker,
            sources=ctx.path.ant_glob('src/c/**/*.c'),
            js=ctx.path.ant_glob(['src/pkjs/**/*.js',
                                  'src/pkjs/**/*.json']),
            binaries=binaries,
            elf_name=app_elf
        )

    ctx.set_env(cached_env)
    ctx.set_group('bundle')
    ctx.pebble_bundle(binaries=binaries)

import os
