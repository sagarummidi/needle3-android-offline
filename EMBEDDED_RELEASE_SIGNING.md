# Needle 3 Embedded APK — Persistent Release Signing

This is a one-time setup. The signing keystore is the identity Android uses to allow future APK updates without uninstalling the app. **Never lose it, regenerate it, commit it, or send it in chat.** Losing it can force an uninstall for future updates, which erases app-private data.

## 1. Create the key privately

Open the repository in GitHub Codespaces and open a terminal. Run the following commands there. They create the keystore under `/tmp`, outside the Git repository.

```bash
set -euo pipefail
umask 077
mkdir -p /tmp/needle3-signing
cd /tmp/needle3-signing

read -rsp "Choose a strong keystore password (save it securely): " KS_PASS; echo
read -rsp "Re-enter password: " KS_PASS2; echo
if [[ "$KS_PASS" != "$KS_PASS2" || ${#KS_PASS} -lt 16 ]]; then
  echo "Passwords must match and be at least 16 characters." >&2
  unset KS_PASS KS_PASS2
  exit 1
fi
unset KS_PASS2
export KS_PASS

keytool -genkeypair -v \
  -keystore needle3-release.jks \
  -storetype PKCS12 \
  -alias needle3 \
  -keyalg RSA -keysize 3072 -validity 10000 \
  -dname "CN=Needle3Embedded,O=Personal,C=IN" \
  -storepass:env KS_PASS -keypass:env KS_PASS

CERT_SHA256="$(LC_ALL=C keytool -list -v -keystore needle3-release.jks -alias needle3 -storepass:env KS_PASS |
  awk '!found && /^[[:space:]]*SHA256:/ { sub(/^[[:space:]]*SHA256:[[:space:]]*/, ""); print; found=1 }' |
  tr -d ':[:space:]' | tr '[:upper:]' '[:lower:]')"
[[ "$CERT_SHA256" =~ ^[0-9a-f]{64}$ ]] || { echo "Certificate fingerprint extraction failed"; exit 1; }
printf '%s\n' "$CERT_SHA256" > cert-sha256.txt

base64 -w 0 needle3-release.jks > keystore-base64.txt
gpg --symmetric --cipher-algo AES256 --output needle3-release.jks.gpg needle3-release.jks
sha256sum needle3-release.jks.gpg > encrypted-backup.sha256

echo "Public certificate SHA-256 (save this for the GitHub variable):"
cat cert-sha256.txt
echo "Encrypted backup checksum:"
cat encrypted-backup.sha256
unset KS_PASS
```

GPG will ask for a separate backup passphrase. Save both passwords and alias `needle3` in a secure password manager. Download `needle3-release.jks.gpg` and `encrypted-backup.sha256` to your phone or another secure location, verify its SHA-256 locally, and keep a second independent encrypted backup. Do not delete the only keystore or backup.

## 2. Add GitHub Actions secrets

In the repository, open **Settings → Secrets and variables → Actions → New repository secret**. Add these four secrets:

| Secret name | Value |
|---|---|
| `KEYSTORE_BASE64` | Entire contents of `keystore-base64.txt` |
| `KEYSTORE_PASS` | The keystore password |
| `KEY_ALIAS` | `needle3` |
| `KEY_PASS` | The same password used above |

Paste the base64 value directly into GitHub's secret field. Do not paste it into chat, a repository file, or a public issue. Never upload the raw `.jks` file to the repository.

Then open **Settings → Secrets and variables → Actions → Variables → New repository variable** and add:

- Name: `EXPECTED_CERT_SHA256`
- Value: the 64-character lowercase fingerprint in `cert-sha256.txt`

## 3. Build and verify the signed APK

Open **Actions → Build experimental embedded Qwen APK → Run workflow**. Select branch `experiment/llama-cpp-minimal-jni-poc`, enable **Build an installable, persistent-key-signed embedded APK**, and run it.

The workflow checks the APK package, offline permission policy, APK v2/v3 signature, and exact certificate fingerprint before uploading the signed artifact. If any check fails, do not install the APK.

## 4. Preserve the signing identity

Keep at least two independently recoverable encrypted backups of `needle3-release.jks`, plus the keystore password, backup passphrase, alias, and certificate fingerprint. Destroy the Codespace only after the encrypted backup has been downloaded and verified and the GitHub secrets and variable have been saved.

**Do not uninstall the currently installed app until the original Qwen GGUF is safely available outside that app.** Uninstalling deletes the app-private imported model.
