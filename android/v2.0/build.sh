#!/bin/bash
set -eu
cd "$(dirname "$0")"
SDK="${WG_SDK:-$PWD/sdk}"
: "${WG_PASSWORD:?Set WG_PASSWORD for your local signing key}"
KEY="${WG_KEY:-$PWD/wolfgrid.p12}"
OUT="$PWD/build"
mkdir -p "$OUT"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/classes" "$work/dex" "$work/tools"
ecj() { java -jar "$SDK/ecj.jar" -proc:none -1.8 "$@"; }
ecj -cp "$SDK/android.jar" -d "$work/classes" src/*.java
ecj -cp "$SDK/sig.jar:$work/classes" -d "$work/tools" tools/Sign.java tests/ReadingTest.java
java -ea -cp "$work/tools:$work/classes" studio.wolf.wolfgrid2.ReadingTest
java -cp "$SDK/r8.jar" com.android.tools.r8.D8 --release --min-api 26 --lib "$SDK/android.jar" --output "$work/dex" "$work"/classes/studio/wolf/wolfgrid2/*.class
"$SDK/aapt2" compile --dir res -o "$work/res.zip"
"$SDK/aapt2" link -I "$SDK/android.jar" --manifest AndroidManifest.xml -A assets -o "$work/base.apk" "$work/res.zip"
python3 - "$work" <<'PY'
import zipfile as z,sys,struct
from pathlib import Path
d=Path(sys.argv[1])
with z.ZipFile(d/'base.apk') as src, z.ZipFile(d/'unsigned.apk','w') as out:
 for name in src.namelist():
  data=src.read(name)
  info=z.ZipInfo(name)
  if name=='resources.arsc':
   pad=(-(out.fp.tell()+30+len(name)))%4
   if pad:info.extra=struct.pack('<HH',0xcafe,pad)+bytes(pad)
  else:info.compress_type=z.ZIP_DEFLATED
  out.writestr(info,data)
 out.write(d/'dex/classes.dex','classes.dex',compress_type=z.ZIP_DEFLATED)
PY
if [ ! -e "$KEY" ]; then
 (umask 077; keytool -genkeypair -alias wolfgrid -keystore "$KEY" -storetype PKCS12 -storepass:env WG_PASSWORD -keyalg RSA -keysize 3072 -validity 10000 -dname 'CN=WolfGrid Local Build,O=Wolf Studio')
fi
java -cp "$work/tools:$SDK/sig.jar" Sign "$KEY" "$work/unsigned.apk" "$OUT/WolfGrid-Mobile-v2.0.apk"
"$SDK/aapt2" dump badging "$OUT/WolfGrid-Mobile-v2.0.apk" | head -16
