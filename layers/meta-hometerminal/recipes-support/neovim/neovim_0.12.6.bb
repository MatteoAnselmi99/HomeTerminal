# neovim with PUC Lua 5.1: LuaJIT does not build on this host (no multilib).
# The bundled Lua dependencies are built natively and for the target.
SUMMARY = "Neovim - editor di testo derivato da Vim"
DESCRIPTION = "Neovim con interprete PUC Lua 5.1 e i parser tree-sitter \
che upstream distribuisce insieme all'editor (c, lua, vim, vimdoc, \
query, markdown)."
HOMEPAGE = "https://neovim.io"
SECTION = "console/utils"

LICENSE = "Apache-2.0 & Vim & MIT"
LIC_FILES_CHKSUM = " \
    file://LICENSE.txt;md5=05b485c2880cb0b3d7dc27f07456ace1 \
    file://bundled/lua/COPYRIGHT;md5=59bdd99bb82238f238cf5c65c21604fd \
    file://bundled/lpeg/lpeg.html;beginline=1388;endline=1421;md5=c6b4557382727a792e7134685abbf862 \
    file://bundled/luv/LICENSE.txt;md5=3b83ef96387f14655fc854ddc3c6bd57 \
    file://bundled/lua-compat53/LICENSE;md5=b863a95a5f6ff64e40a0bb54501225d0 \
    file://bundled/ts-c/LICENSE;md5=52adf5c4bb8fe6703ee211cd5415e4f6 \
    file://bundled/ts-lua/LICENSE.md;md5=aab6641082436ddc4655e6b43dc9fe98 \
    file://bundled/ts-vim/LICENSE;md5=46ca08e8c14dc63f12300d0de691980b \
    file://bundled/ts-vimdoc/LICENSE;md5=86d3f3a95c324c9479bd8986968f4327 \
    file://bundled/ts-query/LICENSE;md5=86d3f3a95c324c9479bd8986968f4327 \
    file://bundled/ts-markdown/LICENSE;md5=f7314d574b0c64fe08b05298f291b604 \
"

GH = "git://github.com"
GHP = "protocol=https;nobranch=1"
BUNDLE = "${BP}/bundled"

SRC_URI = " \
    ${GH}/neovim/neovim.git;${GHP};name=neovim;tag=v${PV};destsuffix=${BP} \
    https://www.lua.org/ftp/lua-5.1.5.tar.gz;name=lua;subdir=${BUNDLE}/lua;striplevel=1 \
    https://github.com/neovim/deps/raw/d495ee6f79e7962a53ad79670cb92488abe0b9b4/opt/lpeg-1.1.0.tar.gz;name=lpeg;subdir=${BUNDLE}/lpeg;striplevel=1 \
    ${GH}/luvit/luv.git;${GHP};name=luv;tag=1.52.1-0;destsuffix=${BUNDLE}/luv \
    ${GH}/lunarmodules/lua-compat-5.3.git;${GHP};name=compat53;tag=v0.13;destsuffix=${BUNDLE}/lua-compat53 \
    ${GH}/tree-sitter/tree-sitter-c.git;${GHP};name=ts-c;tag=v0.24.1;destsuffix=${BUNDLE}/ts-c \
    ${GH}/tree-sitter-grammars/tree-sitter-lua.git;${GHP};name=ts-lua;tag=v0.5.0;destsuffix=${BUNDLE}/ts-lua \
    ${GH}/tree-sitter-grammars/tree-sitter-vim.git;${GHP};name=ts-vim;tag=v0.8.1;destsuffix=${BUNDLE}/ts-vim \
    ${GH}/neovim/tree-sitter-vimdoc.git;${GHP};name=ts-vimdoc;tag=v4.1.0;destsuffix=${BUNDLE}/ts-vimdoc \
    ${GH}/tree-sitter-grammars/tree-sitter-query.git;${GHP};name=ts-query;tag=v0.8.0;destsuffix=${BUNDLE}/ts-query \
    ${GH}/tree-sitter-grammars/tree-sitter-markdown.git;${GHP};name=ts-markdown;tag=v0.5.3;destsuffix=${BUNDLE}/ts-markdown \
"
SRCREV_neovim = "779c36969e31080503be2dfccbcc3f999e289606"
SRCREV_luv = "f65fe9d7616f9fbcd20227fc7a73b38d1c5c180d"
SRCREV_compat53 = "7af7bf7e0db3c9d88881fdf10d880a6e2ab1d095"
SRCREV_ts-c = "7fa1be1b694b6e763686793d97da01f36a0e5c12"
SRCREV_ts-lua = "10fe0054734eec83049514ea2e718b2a56acd0c9"
SRCREV_ts-vim = "3092fcd99eb87bbd0fc434aa03650ba58bd5b43b"
SRCREV_ts-vimdoc = "f061895a0eff1d5b90e4fb60d21d87be3267031a"
SRCREV_ts-query = "a225e21d81201be77da58de614e2b7851735677a"
SRCREV_ts-markdown = "f969cd3ae3f9fbd4e43205431d0ae286014c05b5"
SRCREV_FORMAT = "neovim"
SRC_URI[lua.sha256sum] = "2640fc56a795f29d28ef15e13c34a47e223960b0240e8cb0a82d9b0738695333"
SRC_URI[lpeg.sha256sum] = "4b155d67d2246c1ffa7ad7bc466c1ea899bbc40fef0257cc9c03cecbaed4352a"

inherit cmake pkgconfig

DEPENDS = "libuv utf8proc tree-sitter"

DEPENDS:append:class-target = " neovim-native unibilium"

BUNDLED = "${B}/bundled"

EXTRA_OECMAKE = " \
    -DCMAKE_BUILD_TYPE=Release \
    -DENABLE_LTO=OFF \
    -DPREFER_LUA=ON \
    -DLUA_INCLUDE_DIR=${BUNDLED}/include \
    -DLUA_LIBRARY=${BUNDLED}/lib/liblua5.1.a \
    -DLPEG_LIBRARY=${BUNDLED}/lib/liblpeg.a \
    -DLUV_INCLUDE_DIR=${BUNDLED}/include \
    -DLUV_LIBRARY=${BUNDLED}/lib/libluv.a \
    -DENABLE_LIBINTL=OFF \
    -DENABLE_TRANSLATIONS=OFF \
"

EXTRA_OECMAKE:append:class-native = " \
    -DENABLE_UNIBILIUM=OFF \
    -DLUA_PRG=${BUNDLED}/bin/lua5.1 \
    -DICONV_INCLUDE_DIR=${STAGING_INCDIR_NATIVE} \
    -DLUA_MATH_LIBRARY:STRING=-lm \
"

EXTRA_OECMAKE:append:class-target = " \
    -DLUA_PRG=${STAGING_BINDIR_NATIVE}/nvim-lua5.1 \
    -DLUA_GEN_PRG=${STAGING_BINDIR_NATIVE}/nvim-lua5.1 \
    -DNLUA0_HOST_PRG=${STAGING_LIBDIR_NATIVE}/nvim-host/nlua0.so \
    -DNVIM_HOST_PRG=${STAGING_BINDIR_NATIVE}/nvim \
    -DCOMPILE_LUA=OFF \
"

build_bundled_lua () {
    install -d ${BUNDLED}/include/luv ${BUNDLED}/lib ${BUNDLED}/bin ${BUNDLED}/obj

    cp -r ${S}/bundled/lua/src ${BUNDLED}/lua-src
    sed -i -e 's|^\(#define LUA_ROOT[[:space:]]*"\)/usr/local/|\1${prefix}/|' \
        ${BUNDLED}/lua-src/luaconf.h
    oe_runmake -C ${BUNDLED}/lua-src all \
        CC="${CC}" AR="${AR} rc" RANLIB="${RANLIB}" \
        CFLAGS="${CFLAGS} -fPIC -DLUA_USE_POSIX -DLUA_USE_DLOPEN" \
        MYLDFLAGS="${LDFLAGS}" MYLIBS="-Wl,-E -ldl"
    install -m 0644 ${BUNDLED}/lua-src/lua.h ${BUNDLED}/lua-src/luaconf.h \
        ${BUNDLED}/lua-src/lualib.h ${BUNDLED}/lua-src/lauxlib.h \
        ${BUNDLED}/include/
    install -m 0644 ${BUNDLED}/lua-src/liblua.a ${BUNDLED}/lib/liblua5.1.a
    install -m 0755 ${BUNDLED}/lua-src/lua ${BUNDLED}/bin/lua5.1

    for f in ${S}/bundled/lpeg/*.c; do
        ${CC} ${CFLAGS} -fPIC -w -I${BUNDLED}/include \
            -c $f -o ${BUNDLED}/obj/lpeg-$(basename $f .c).o
    done
    ${AR} rcs ${BUNDLED}/lib/liblpeg.a ${BUNDLED}/obj/lpeg-*.o

    ${CC} ${CFLAGS} -fPIC -w -DLUA_USE_DLOPEN \
        -I${BUNDLED}/include -I${S}/bundled/lua-compat53/c-api \
        -c ${S}/bundled/luv/src/luv.c -o ${BUNDLED}/obj/luv.o
    ${AR} rcs ${BUNDLED}/lib/libluv.a ${BUNDLED}/obj/luv.o
    for h in luv.h util.h lhandle.h lreq.h; do
        install -m 0644 ${S}/bundled/luv/src/$h ${BUNDLED}/include/luv/
    done
}

build_parser () {
    ${CC} ${CFLAGS} -fPIC -w -shared ${LDFLAGS} -I$2 $2/*.c \
        -o ${BUNDLED}/parser/$1.so
}

build_bundled_parsers () {
    install -d ${BUNDLED}/parser
    for lang in c lua vim vimdoc query; do
        build_parser $lang ${S}/bundled/ts-$lang/src
    done
    build_parser markdown ${S}/bundled/ts-markdown/tree-sitter-markdown/src
    build_parser markdown_inline ${S}/bundled/ts-markdown/tree-sitter-markdown-inline/src
}

NVIM_TS_PARSERS = "1"
NVIM_TS_PARSERS:class-native = "0"

do_configure:prepend () {
    rm -rf ${BUNDLED}
    build_bundled_lua
    if [ "${NVIM_TS_PARSERS}" = "1" ]; then
        build_bundled_parsers
    fi
}

do_compile:prepend () {
    export XDG_CONFIG_HOME="${WORKDIR}/xdg/config"
    export XDG_DATA_HOME="${WORKDIR}/xdg/data"
    export XDG_STATE_HOME="${WORKDIR}/xdg/state"
    export XDG_CACHE_HOME="${WORKDIR}/xdg/cache"
}

do_compile:prepend:class-target () {
    export VIMRUNTIME="${STAGING_DATADIR_NATIVE}/nvim/runtime"
}

do_install:append:class-native () {
    install -d ${D}${libdir}/nvim-host
    install -m 0755 ${B}/lib/*nlua0.so ${D}${libdir}/nvim-host/nlua0.so
    install -m 0755 ${BUNDLED}/bin/lua5.1 ${D}${bindir}/nvim-lua5.1
}

do_install:append:class-target () {
    install -d ${D}${libdir}/nvim/parser
    install -m 0755 ${BUNDLED}/parser/*.so ${D}${libdir}/nvim/parser/

    rm -rf ${D}${datadir}/applications ${D}${datadir}/icons
}

FILES:${PN} += " \
    ${datadir}/nvim \
    ${libdir}/nvim \
"

RDEPENDS:${PN}:class-target = "ncurses-terminfo-base"

BBCLASSEXTEND = "native"
