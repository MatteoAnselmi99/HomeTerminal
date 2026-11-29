# Pi-hole core scripts and web panel: two repositories, each at its own tag.
SUMMARY = "Pi-hole: blocco della pubblicita' per tutta la rete (script e pannello web)"
DESCRIPTION = "Gli script di Pi-hole (pihole, gravity.sh e gli altri) e il \
pannello web, messi dove li mette l'installatore di Pi-hole \
(basic-install.sh), che su Yocto non si puo' usare: vuole apt, dnf o apk. \
Il motore e' pihole-FTL (recipe pihole-ftl). Il servizio resta spento: lo \
accende l'applicazione Pi-hole della scrivania (servizi)."
HOMEPAGE = "https://pi-hole.net"
LICENSE = "EUPL-1.2"
LIC_FILES_CHKSUM = " \
    file://LICENSE;md5=b88cc6a18c38fa0e92cb1bb7f97b4f8f \
    file://${UNPACKDIR}/web/LICENSE;md5=e0fbee952ed27d972a79a2a0e23427de \
"

PV_WEB = "6.6.1"
SRC_URI = " \
    git://github.com/pi-hole/pi-hole.git;protocol=https;branch=master;tag=v${PV};name=nucleo;destsuffix=pi-hole \
    git://github.com/pi-hole/web.git;protocol=https;branch=master;tag=v${PV_WEB};name=web;destsuffix=web \
    file://pihole.cron \
"
SRCREV_nucleo = "f503a65d3a07cb71fd931389f1d3babf718249aa"
SRCREV_web = "fb699c4e3fd6965d1c9a5253250d8a9b3c6f7a0e"
SRCREV_FORMAT = "nucleo_web"
S = "${UNPACKDIR}/pi-hole"

inherit allarch useradd systemd

USERADD_PACKAGES = "${PN}"
GROUPADD_PARAM:${PN} = "-r pihole"
USERADD_PARAM:${PN} = "-r -g pihole -M -d /etc/pihole -s /sbin/nologin pihole"

do_compile[noexec] = "1"

do_install() {
    install -d ${D}${sysconfdir}/.pihole
    cp -R --no-preserve=ownership ${S}/advanced ${S}/gravity.sh ${S}/pihole ${S}/LICENSE \
        ${D}${sysconfdir}/.pihole/

    install -d ${D}/opt/pihole
    install -m 0755 ${S}/gravity.sh ${D}/opt/pihole/
    install -m 0755 ${S}/advanced/Scripts/*.sh ${D}/opt/pihole/
    install -m 0755 ${S}/advanced/Scripts/COL_TABLE ${D}/opt/pihole/
    install -m 0755 ${S}/advanced/Templates/pihole-FTL-prestart.sh ${D}/opt/pihole/
    install -m 0755 ${S}/advanced/Templates/pihole-FTL-poststop.sh ${D}/opt/pihole/
    install -d ${D}/usr/local/bin ${D}${bindir}
    install -m 0755 ${S}/pihole ${D}/usr/local/bin/pihole
    ln -sf ../local/bin/pihole ${D}${bindir}/pihole

    install -D -m 0644 ${S}/advanced/Templates/pihole-FTL.systemd \
        ${D}${systemd_system_unitdir}/pihole-FTL.service

    install -d -m 0775 ${D}${sysconfdir}/pihole
    echo "https://raw.githubusercontent.com/StevenBlack/hosts/master/hosts" \
        > ${D}${sysconfdir}/pihole/adlists.list
    install -d -m 0775 ${D}${sysconfdir}/pihole/hosts
    install -m 0660 /dev/null ${D}${sysconfdir}/pihole/hosts/custom.list
    chown -R pihole:pihole ${D}${sysconfdir}/pihole

    install -d ${D}/var/www/html/admin
    cd ${UNPACKDIR}/web
    cp -R --no-preserve=ownership *.lp img scripts style vendor LICENSE ${D}/var/www/html/admin/

    install -D -m 0644 ${UNPACKDIR}/pihole.cron ${D}${sysconfdir}/cron.d/pihole
    install -d ${D}${sysconfdir}/logrotate.d
    sed -e 's|# su #|su pihole pihole|' ${S}/advanced/Templates/logrotate \
        > ${D}${sysconfdir}/logrotate.d/pihole
    chmod 0644 ${D}${sysconfdir}/logrotate.d/pihole
}

FILES:${PN} = " \
    ${sysconfdir}/.pihole \
    /opt/pihole \
    /usr/local/bin/pihole \
    ${bindir}/pihole \
    ${systemd_system_unitdir}/pihole-FTL.service \
    ${sysconfdir}/pihole \
    /var/www/html/admin \
    ${sysconfdir}/cron.d/pihole \
    ${sysconfdir}/logrotate.d/pihole \
"
CONFFILES:${PN} = "${sysconfdir}/pihole/adlists.list ${sysconfdir}/pihole/hosts/custom.list"

SYSTEMD_SERVICE:${PN} = "pihole-FTL.service"
SYSTEMD_AUTO_ENABLE:${PN} = "disable"

RDEPENDS:${PN} = " \
    pihole-ftl \
    bash \
    curl \
    ca-certificates \
    bind-utils \
    jq \
    gawk \
    grep \
    sed \
    coreutils \
    findutils \
    diffutils \
    iproute2 \
    iproute2-ss \
    killall \
    sudo \
    logrotate \
    cronie \
    util-linux-su \
    procps \
"
