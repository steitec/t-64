# PlatformIO post-script: name and version in the app descriptor.
# Arduino builds carry project_name "arduino-lib-builder" and the core's
# version in esp_app_desc_t; T-Boot (and esptool image_info) show those.
# Before the .bin is made, the ELF's descriptor gets project_name "t-64" and
# the version from git (tag vMAJOR.MINOR.PATCH, like T-Boot):
#   tagged commit -> 0.1.0, later commits -> 0.1.0-3-gabc1234, changes -> -dirty
import struct
import subprocess

Import("env")

MAGIC = struct.pack("<I", 0xABCD5432)
NAME = b"t-64"


def describe():
    try:
        out = subprocess.run(
            ["git", "describe", "--tags", "--dirty", "--match", "v[0-9]*"],
            cwd=env.subst("$PROJECT_DIR"), capture_output=True, text=True,
            check=True).stdout
        return out.strip().lstrip("v")
    except Exception:
        return "0.0.0-dev"


def patch_app_desc(source, target, env):
    elf = str(source[0])
    data = bytearray(open(elf, "rb").read())
    # esp_app_desc_t: magic, secure_version, reserv1[2], version[32] (+16),
    # project_name[32] (+48)
    pos = data.find(MAGIC)
    while pos >= 0 and data[pos + 48:pos + 48 + 32].split(b"\0")[0] not in (
            b"arduino-lib-builder", NAME):
        pos = data.find(MAGIC, pos + 4)
    if pos < 0:
        print("app_desc.py: esp_app_desc_t not found, name not set")
        return
    version = describe().encode()[:31]
    data[pos + 16:pos + 48] = version.ljust(32, b"\0")
    data[pos + 48:pos + 80] = NAME.ljust(32, b"\0")
    open(elf, "wb").write(data)
    print("app descriptor: %s %s" % (NAME.decode(), version.decode()))


env.AddPreAction("$BUILD_DIR/${PROGNAME}.bin", patch_app_desc)
