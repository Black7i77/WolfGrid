#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p sdk
cd sdk
curl -fsSL https://repo.maven.apache.org/maven2/com/google/android/android/4.1.1.4/android-4.1.1.4.jar -o android.jar
curl -fsSL https://dl.google.com/dl/android/maven2/com/android/tools/build/aapt2/8.2.2-10154469/aapt2-8.2.2-10154469-linux.jar -o aapt.jar
unzip -o aapt.jar aapt2
chmod +x aapt2
curl -fsSL https://storage.googleapis.com/r8-releases/raw/8.3.37/r8.jar -o r8.jar
curl -fsSL https://repo.maven.apache.org/maven2/org/eclipse/jdt/ecj/3.33.0/ecj-3.33.0.jar -o ecj.jar
curl -fsSL https://dl.google.com/dl/android/maven2/com/android/tools/build/apksig/8.2.2/apksig-8.2.2.jar -o sig.jar
sha256sum -c ../tools/checksums
