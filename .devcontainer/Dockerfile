FROM mcr.microsoft.com/devcontainers/cpp:1-ubuntu-24.04

RUN apt-get update 

# Install basic tools
RUN export DEBIAN_FRONTEND=noninteractive \
    && apt-get -y install \
    g++ cmake extra-cmake-modules ninja-build \
    qt6-base-dev qt6-tools-dev-tools qt6-tools-dev \
    libsdl2-dev libxi-dev libxtst-dev libx11-dev itstool gettext \
    clang-format

# Install Qt6 GDB pretty-printers for readable Qt types during debugging
RUN git clone --depth 1 --revision 3f2879f79cdcb9ac0cca8c8f2ada67c5621e7ac3 --filter=blob:none --sparse https://github.com/winseros/Qt6Renderer.git /tmp/qt6renderer \
    && git -C /tmp/qt6renderer sparse-checkout set python/gdb/qt6renderer \
    && mv /tmp/qt6renderer/python/gdb/qt6renderer /usr/local/share/qt6renderer \
    && rm -rf /tmp/qt6renderer \
    && printf '%s\n' \
        'python' \
        'import sys' \
        'sys.path.append("/usr/local/share")' \
        'import qt6renderer' \
        '_qt = qt6renderer.lookup.qt()' \
        '_orig_version = _qt.version' \
        'def _safe_qt_version():' \
        '    try:' \
        '        return _orig_version()' \
        '    except Exception:' \
        '        return 0x060402' \
        '_qt.version = _safe_qt_version' \
        'gdb.pretty_printers.append(qt6renderer.qt6_lookup)' \
        'end' \
        'set print pretty on' \
        >> /etc/gdb/gdbinit

# Install xeyes for testing dev environment
RUN apt-get install -y --no-install-recommends x11-apps
# if xeyes returns error: "Error: Can't open display: :0"
# launch on host machine command xhost +local:
