#!/usr/bin/env bash
# Owner runs locally, authenticated to their GitHub repository. No key in git.
set -euo pipefail
umask 077
REPO=umit-akin/Sevimli-Robot-Mino
for c in gh openssl keytool python3; do command -v "$c" >/dev/null || { echo "$c gerekli"; exit 1; }; done
gh auth status >/dev/null || { echo "Önce gh auth login çalıştır."; exit 1; }
# Default: never replace an existing signing secret. The explicit placeholder
# recovery path is allowed only before any anchored, signed distribution.
REPLACE_PLACEHOLDER=false
if [ "${1:-}" = --replace-placeholder ]; then
  REPLACE_PLACEHOLDER=true
  shift
fi
if [ "$#" -gt 1 ]; then echo "Kullanım: $0 [--replace-placeholder] [anahtar-klasörü]"; exit 1; fi
existing="$(gh secret list --repo "$REPO" --json name --jq '.[].name')"
vars="$(gh variable list --repo "$REPO" --json name --jq '.[].name')"
if grep -Eq '^MINO_(APK_CERT_SHA256|OTA_PUBLIC_KEY|OTA_PUBLIC_SHA256)$' <<<"$vars"; then
 echo "Bir güven çıpası zaten var; mevcut imzayı değiştirme.";exit 1
fi
# A prior OTA publication forbids generating a replacement in either mode,
# even if all Actions secrets and variables were accidentally deleted.
check_no_ota_release() {
  local ota
  ota="$(gh api --paginate "repos/$REPO/releases" --jq '.[] | select(any(.assets[]?; .name | endswith(".mino"))) | .tag_name')"
  if [ -n "$ota" ]; then
    echo "Bir OTA yayını mevcut. Anahtar değiştirilemez."; exit 1
  fi
}
check_no_ota_release
matching="$(grep -E '^MINO_(KEYSTORE_BASE64|STORE_PASSWORD|KEY_ALIAS|KEY_PASSWORD|OTA_PRIVATE_KEY)$' <<<"$existing" || true)"
if [ -n "$matching" ]; then
  if [ "$REPLACE_PLACEHOLDER" != true ] || [ "$matching" != MINO_KEYSTORE_BASE64 ]; then
    echo "Gerçek veya kısmi imza ayarları mevcut. Eski anahtarları koruyup eksik ayarları tamamla."; exit 1
  fi
  printf '%s\n' "Yalnız MINO_KEYSTORE_BASE64 yer tutucu sırrı yenilenecek. Bu seçenek gerçek bir keystore oluşturulmadıysa ve kalıcı imzalı APK hiç dağıtılmadıysa kullanılabilir."
  read -r -p "Bunları doğruluyorsan YER-TUTUCU yaz: " confirm
  [ "$confirm" = YER-TUTUCU ] || exit 1
elif [ "$REPLACE_PLACEHOLDER" = true ]; then
  echo "Yer tutucu sırrı bulunamadı; normal ilk kurulum komutunu kullan."; exit 1
fi
KEYDIR="${1:-$HOME/.mino-release-keys}"
if [ -e "$KEYDIR" ]; then echo "Anahtar klasörü zaten var, üstüne yazılmayacak: $KEYDIR";exit 1;fi
printf '%s\n' "Anahtarlar yalnızca $KEYDIR altında oluşturulacak ve GitHub şifreli Actions sırlarına aktarılacak."
read -r -p "Devam etmek için IMZA yaz: " yes
[ "$yes" = IMZA ] || exit 1
mkdir -m 700 "$KEYDIR"
export MINO_PASS="$(openssl rand -hex 24)"
printf '%s\n' "$MINO_PASS" > "$KEYDIR/android-password.txt"
keytool -genkeypair -keystore "$KEYDIR/mino-release.p12" -storetype PKCS12 -alias mino-release -keyalg RSA -keysize 3072 -validity 10000 -dname "CN=Mino Release" -storepass:env MINO_PASS -keypass:env MINO_PASS
openssl genpkey -algorithm EC -pkeyopt ec_paramgen_curve:P-256 -out "$KEYDIR/mino-ota-private.pem"
openssl pkey -in "$KEYDIR/mino-ota-private.pem" -pubout -out "$KEYDIR/mino-ota-public.pem"
keytool -exportcert -keystore "$KEYDIR/mino-release.p12" -alias mino-release -storepass:env MINO_PASS -file "$KEYDIR/mino-release-cert.der"
CERT="$(openssl dgst -sha256 -r "$KEYDIR/mino-release-cert.der" | cut -d' ' -f1)"
PUB="$(openssl dgst -sha256 -r "$KEYDIR/mino-ota-public.pem" | cut -d' ' -f1)"
# Verify settings have not changed while the owner generated local keys.
if [ "$existing" != "$(gh secret list --repo "$REPO" --json name --jq '.[].name')" ] ||
   [ "$vars" != "$(gh variable list --repo "$REPO" --json name --jq '.[].name')" ]; then
  echo "GitHub imza ayarları değişti. Yazma yapılmadı; $KEYDIR içindeki anahtarları koru ve incele."; exit 1
fi
check_no_ota_release
# gh encrypts secrets via repository public key. No secret argument or log.
openssl base64 -A -in "$KEYDIR/mino-release.p12" | gh secret set MINO_KEYSTORE_BASE64 -R "$REPO"
printf '%s' "$MINO_PASS" | gh secret set MINO_STORE_PASSWORD -R "$REPO"
printf '%s' "$MINO_PASS" | gh secret set MINO_KEY_PASSWORD -R "$REPO"
printf '%s' mino-release | gh secret set MINO_KEY_ALIAS -R "$REPO"
gh secret set MINO_OTA_PRIVATE_KEY -R "$REPO" < "$KEYDIR/mino-ota-private.pem"
printf '%s' "$CERT" | gh variable set MINO_APK_CERT_SHA256 -R "$REPO"
gh variable set MINO_OTA_PUBLIC_KEY -R "$REPO" < "$KEYDIR/mino-ota-public.pem"
printf '%s' "$PUB" | gh variable set MINO_OTA_PUBLIC_SHA256 -R "$REPO"
unset MINO_PASS
printf '%s\n' "Kalıcı APK imza parmak izi: $CERT" "Robot doğrulama anahtarı SHA-256: $PUB" "Anahtarları şifreli, çevrimdışı yedekle; bu betiği yeniden çalıştırıp anahtar değiştirme."
printf '%s\n' "İlk USB kurulumu: python3 araclar/ota_paket.py header \"$KEYDIR/mino-ota-public.pem\" yazilim/MINO_C3/ota_public.h" "Yayın: gh workflow run mino-release.yml -R $REPO --ref main -f publish=true"
