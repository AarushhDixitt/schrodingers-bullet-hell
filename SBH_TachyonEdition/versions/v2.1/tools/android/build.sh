#!/bin/bash
# Makes the Android app, build-android/release/SBH_TachyonEdition.apk. Started by "./build.sh android".
#
# An .apk is a zip: the game's library for each kind of processor, the data folder, a little Java, the icon. This script makes
# the parts one after another with Android's own tools, without Gradle or Android Studio in between, so that every step can be
# seen. It needs Java and
#   ANDROID_HOME   the folder of Android's SDK, with "build-tools;35.0.0", "platforms;android-35" and "ndk;28.2.13676358"
#   SBH_KEY        the file with the key the app is signed with, SBH_KEY_WORD its password. Without one, a throwaway key is made:
#                  good for trying out, but Android takes an update only if it has the same key as the version before
#   SBH_ABIS       for which processors. arm64-v8a is every phone of the last years; x86_64 is the emulator and some Chromebooks
set -e; cd "$(dirname "$0")/../.."
ABIS=${SBH_ABIS:-"arm64-v8a x86_64"}; TOOLS=$ANDROID_HOME/build-tools/35.0.0; JAR=$ANDROID_HOME/platforms/android-35/android.jar; NDK=$ANDROID_HOME/ndk/28.2.13676358
[ -d "$TOOLS" ] && [ -f "$JAR" ] && [ -d "$NDK" ] || { echo "ANDROID_HOME has to have build-tools 35.0.0, platform 35 and NDK 28.2.13676358"; exit 1; }
VERSION=$(sed -n 's/^project(.* VERSION \([0-9]*\)\.\([0-9]*\)\.\([0-9]*\).*/\1 \2 \3/p' CMakeLists.txt); read -r A B C <<< "$VERSION"; NAME=$A.$B; [ "$C" = 0 ] || NAME=$NAME.$C; CODE=$((A * 10000 + B * 100 + C)) # Android compares the second number: a newer version needs a higher one
OUT=$PWD/build-android; mkdir -p "$OUT/release"; rm -rf "$OUT/app"; mkdir -p "$OUT/app/assets" "$OUT/classes"

for abi in $ABIS; do # 1. the game itself, once for each processor
  [ -f "$OUT/$abi/build.ninja" ] || cmake -S . -B "$OUT/$abi" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" -DANDROID_ABI=$abi -DANDROID_PLATFORM=android-26 -DANDROID_STL=c++_static
  cmake --build "$OUT/$abi" --target main; mkdir -p "$OUT/app/lib/$abi"; "$NDK"/toolchains/llvm/prebuilt/*/bin/llvm-strip -o "$OUT/app/lib/$abi/libmain.so" "$OUT/$abi/libmain.so"
done
SDL=$(ls -d "$OUT"/*/_deps/sdl3-src | head -1)/android-project/app/src/main/java # 2. SDL's Java half and ours
rm -rf "$OUT/classes"; mkdir -p "$OUT/classes"; javac -nowarn --release 11 -encoding UTF-8 -classpath "$JAR" -d "$OUT/classes" $(find "$SDL" android/java -name '*.java') 2> "$OUT/javac.txt" || { cat "$OUT/javac.txt"; exit 1; }
"$TOOLS/d8" --release --min-api 26 --lib "$JAR" --output "$OUT/app" $(find "$OUT/classes" -name '*.class')
cp -r data "$OUT/app/assets/data" # 3. everything goes into one zip
"$TOOLS/aapt2" compile --dir android/res -o "$OUT/res.zip"
"$TOOLS/aapt2" link -o "$OUT/raw.apk" -I "$JAR" --manifest android/AndroidManifest.xml --version-code $CODE --version-name $NAME -A "$OUT/app/assets" "$OUT/res.zip"
(cd "$OUT/app" && zip -q "$OUT/raw.apk" classes.dex && zip -q -0 -r "$OUT/raw.apk" lib) # the libraries stay unpacked, Android runs them from inside the app
"$TOOLS/zipalign" -f -P 16 4 "$OUT/raw.apk" "$OUT/even.apk"
KEY=$SBH_KEY; WORD=$SBH_KEY_WORD; if [ -z "$KEY" ]; then KEY=$OUT/throwaway.jks; WORD=throwaway; [ -f "$KEY" ] || keytool -genkeypair -keystore "$KEY" -storepass $WORD -alias game -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=Throwaway" 2> /dev/null; echo "signed with a throwaway key"; fi
SBH_WORD="$WORD" "$TOOLS/apksigner" sign --ks "$KEY" --ks-pass env:SBH_WORD --out "$OUT/release/SBH_TachyonEdition.apk" "$OUT/even.apk"
"$TOOLS/apksigner" verify --print-certs "$OUT/release/SBH_TachyonEdition.apk" | head -2; ls -l "$OUT/release/SBH_TachyonEdition.apk"
