SUMMARY = "Neovim - editor di testo derivato da Vim"
DESCRIPTION = "Neovim con interprete PUC Lua 5.1 e i parser tree-sitter \
che upstream distribuisce insieme all'editor (c, lua, vim, vimdoc, \
query, markdown)."
HOMEPAGE = "https://neovim.io"
SECTION = "console/utils"

# Apache-2.0 e Vim: neovim. MIT: Lua 5.1, lpeg, lua-compat-5.3 e i
# parser tree-sitter. luv e' Apache-2.0 anche lui.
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

# =====================================================================
# PERCHE' PUC LUA 5.1 E NON LUAJIT
# =====================================================================
# Upstream preferisce LuaJIT, ma LuaJIT per un bersaglio a 32 bit va
# costruito con un compilatore host a 32 bit (HOST_CC="gcc -m32"): la
# recipe di meta-oe aggiunge -m32 e sull'host di build manca la
# multilib (libc6-dev-i386, lib32gcc). PUC Lua 5.1 e' l'alternativa che
# neovim supporta ufficialmente (PREFER_LUA), e non chiede niente
# all'host. Si perde: velocita' del JIT, e i plugin che usano "ffi" o
# "jit" (pochi). Per tornare a LuaJIT serve la multilib sull'host, poi
# PREFER_LUA=OFF e DEPENDS su luajit.
#
# =====================================================================
# DIPENDENZE INCORPORATE
# =====================================================================
# Lua 5.1, lpeg e luv (con lua-compat-5.3) non esistono come recipe nei
# layer, e servono solo come librerie statiche dentro l'eseguibile di
# neovim: e' lo stesso modo in cui le usa upstream (cmake.deps). Si
# scaricano qui, nelle stesse versioni di cmake.deps/deps.txt, e si
# compilano in do_configure (sotto), perche' il CMake di neovim deve
# gia' trovarle quando parte.
#
# Da GitHub si scarica con git e tag, non con gli archivi
# .../archive/v<versione>.tar.gz: il QA di openembedded-core li rifiuta
# (src-uri-bad), perche' GitHub li rigenera e lo sha256 puo' cambiare.
# tag= fa verificare a bitbake che SRCREV sia davvero quel tag.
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

# =====================================================================
# CROSS-COMPILE: LA META' CHE GIRA SULL'HOST
# =====================================================================
# Durante la build neovim esegue codice suo:
#   - generatori Lua (header C, metadati dell'API) caricati da un
#     interprete Lua 5.1 insieme al modulo C "nlua0" (mpack + lpeg);
#   - l'eseguibile nvim stesso, per generare i tag dell'help.
# Compilati per ARM non girerebbero sull'host. Li fornisce neovim-native
# (questa stessa recipe, classe native), e qui si passano i percorsi:
# NLUA0_HOST_PRG e NVIM_HOST_PRG sono le variabili che il CMake di
# upstream prevede apposta per il cross-compile.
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
# CMAKE_BUILD_TYPE va dato: senza, il CMake di neovim sceglie Debug.
# LTO spento: col compilatore cross allunga molto il link e non porta
# niente di misurabile su un editor.

# La versione native serve solo alla build (generatori e helptags): niente
# interfaccia da terminale, quindi niente unibilium.
#
# iconv.h e libm nella build native sono quelli della glibc dell'host,
# che compilatore e linker trovano da soli; ma il toolchain file di
# cmake.bbclass confina le ricerche di CMake al sysroot native, dove non
# ci sono, e FindIconv/FindLua falliscono. Si danno a mano: una cartella
# di include valida, e -lm come opzione del linker. Il ":STRING" serve:
# senza tipo, find_library tratta il valore come FILEPATH e lo fa
# diventare <cartella di build>/-lm, un file che ninja cerca e non trova.
EXTRA_OECMAKE:append:class-native = " \
    -DENABLE_UNIBILIUM=OFF \
    -DLUA_PRG=${BUNDLED}/bin/lua5.1 \
    -DICONV_INCLUDE_DIR=${STAGING_INCDIR_NATIVE} \
    -DLUA_MATH_LIBRARY:STRING=-lm \
"

# COMPILE_LUA=OFF: i sorgenti Lua incorporati nell'eseguibile andrebbero
# precompilati in bytecode dall'interprete dell'HOST, e il bytecode di
# PUC Lua non e' portabile fra architetture con size_t diverso (x86_64
# contro ARM a 32 bit). Restano testo, e si compilano all'avvio.
EXTRA_OECMAKE:append:class-target = " \
    -DLUA_PRG=${STAGING_BINDIR_NATIVE}/nvim-lua5.1 \
    -DLUA_GEN_PRG=${STAGING_BINDIR_NATIVE}/nvim-lua5.1 \
    -DNLUA0_HOST_PRG=${STAGING_LIBDIR_NATIVE}/nvim-host/nlua0.so \
    -DNVIM_HOST_PRG=${STAGING_BINDIR_NATIVE}/nvim \
    -DCOMPILE_LUA=OFF \
"

# Lua 5.1 + lpeg + luv come librerie statiche in ${BUNDLED}. Con i CC,
# CFLAGS e LDFLAGS della classe corrente: le stesse righe producono la
# versione host per neovim-native e quella ARM per neovim.
build_bundled_lua () {
    install -d ${BUNDLED}/include/luv ${BUNDLED}/lib ${BUNDLED}/bin ${BUNDLED}/obj

    # Lua 5.1.5. Il bersaglio "linux" del Makefile vorrebbe readline: le
    # due macro sotto sono quello che resta di LUA_USE_LINUX senza
    # readline (stessa scelta di cmake.deps/cmake/BuildLua.cmake).
    # LUA_ROOT a ${prefix}: i moduli Lua si cercano in /usr, non in
    # /usr/local.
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

    # lpeg 1.1.0
    for f in ${S}/bundled/lpeg/*.c; do
        ${CC} ${CFLAGS} -fPIC -w -I${BUNDLED}/include \
            -c $f -o ${BUNDLED}/obj/lpeg-$(basename $f .c).o
    done
    ${AR} rcs ${BUNDLED}/lib/liblpeg.a ${BUNDLED}/obj/lpeg-*.o

    # luv: src/luv.c include tutti gli altri .c, e compat-5.3.h senza
    # COMPAT53_PREFIX si porta dietro compat-5.3.c come funzioni static.
    ${CC} ${CFLAGS} -fPIC -w -DLUA_USE_DLOPEN \
        -I${BUNDLED}/include -I${S}/bundled/lua-compat53/c-api \
        -c ${S}/bundled/luv/src/luv.c -o ${BUNDLED}/obj/luv.o
    ${AR} rcs ${BUNDLED}/lib/libluv.a ${BUNDLED}/obj/luv.o
    for h in luv.h util.h lhandle.h lreq.h; do
        install -m 0644 ${S}/bundled/luv/src/$h ${BUNDLED}/include/luv/
    done
}

# I parser tree-sitter che upstream installa con neovim. Senza, l'help
# (:help), i file Lua e markdown aprono con un errore: i loro ftplugin
# chiamano vim.treesitter.start().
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

# In do_configure e non in do_compile: il CMake di neovim deve trovare
# header e librerie gia' alla configurazione (FindLua legge la versione
# da lua.h). ${B} viene svuotata all'inizio di do_configure
# (cleandirs di cmake.bbclass), quindi si ricompilano ogni volta,
# coerenti col resto.
#
# Un solo prepend, con la scelta dentro: con un do_configure:prepend e
# un do_configure:prepend:class-target separati bitbake li mette in un
# ordine che non e' quello in cui sono scritti, e la pulizia di uno
# cancellava i parser appena compilati dall'altro.
NVIM_TS_PARSERS = "1"
NVIM_TS_PARSERS:class-native = "0"

do_configure:prepend () {
    rm -rf ${BUNDLED}
    build_bundled_lua
    if [ "${NVIM_TS_PARSERS}" = "1" ]; then
        build_bundled_parsers
    fi
}

# nvim scrive log e stato in $XDG_STATE_HOME: le esecuzioni durante la
# build (helptags) restano dentro WORKDIR invece di sporcare la home di
# chi lancia bitbake.
do_compile:prepend () {
    export XDG_CONFIG_HOME="${WORKDIR}/xdg/config"
    export XDG_DATA_HOME="${WORKDIR}/xdg/data"
    export XDG_STATE_HOME="${WORKDIR}/xdg/state"
    export XDG_CACHE_HOME="${WORKDIR}/xdg/cache"
}

do_compile:prepend:class-target () {
    export VIMRUNTIME="${STAGING_DATADIR_NATIVE}/nvim/runtime"
}

# neovim-native esporta i due attrezzi che la build ARM esegue sull'host.
# L'interprete prende un nome proprio per non pestare un eventuale "lua"
# di un'altra recipe nel sysroot native.
do_install:append:class-native () {
    install -d ${D}${libdir}/nvim-host
    install -m 0755 ${B}/lib/*nlua0.so ${D}${libdir}/nvim-host/nlua0.so
    install -m 0755 ${BUNDLED}/bin/lua5.1 ${D}${bindir}/nvim-lua5.1
}

do_install:append:class-target () {
    install -d ${D}${libdir}/nvim/parser
    install -m 0755 ${BUNDLED}/parser/*.so ${D}${libdir}/nvim/parser/

    # Lanciatore e icona per i desktop grafici, che qui non ci sono.
    # Tenere il .desktop vorrebbe dire ereditare mime-xdg (e il suo
    # database MIME) per niente.
    rm -rf ${D}${datadir}/applications ${D}${datadir}/icons
}

# La cartella si chiama nvim, non ${BPN}: i FILES di default non la
# prendono. Runtime e help vanno nel pacchetto principale, non in -doc:
# :help li legge, sono parte dell'editor.
FILES:${PN} += " \
    ${datadir}/nvim \
    ${libdir}/nvim \
"

# unibilium legge le descrizioni dei terminali da /etc/terminfo e
# /usr/share/terminfo. Senza, nvim parte con un terminale "dumb".
RDEPENDS:${PN}:class-target = "ncurses-terminfo-base"

BBCLASSEXTEND = "native"
