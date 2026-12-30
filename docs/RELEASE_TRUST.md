# Windows release trust

The Windows release package contains the native VentuSample executable and an Inno Setup installer. The release workflow can Authenticode-sign the application before creating its package manifest/ZIP, then sign the installer after it is built. Existing GitHub artifact attestations remain enabled.

## Configure publisher signing

Create repository Actions secrets:

- `WINDOWS_SIGNING_CERT_BASE64`: Base64-encoded PFX containing a trusted code-signing certificate and private key.
- `WINDOWS_SIGNING_CERT_PASSWORD`: PFX password.

Optional Actions variable: `WINDOWS_SIGNING_TIMESTAMP_URL` (defaults to `http://timestamp.digicert.com`).

Generate Base64 locally:

```powershell
[Convert]::ToBase64String([IO.File]::ReadAllBytes(".\publisher.pfx"))
```

Add the values under **Settings → Secrets and variables → Actions**. Never commit the PFX, password, or private key. Signing runs on tag-based releases after the application is built and before the release manifest and ZIP are generated; the installer is signed after it is compiled.

The helper validates the certificate validity period and Code Signing EKU, imports the identity temporarily into the current-user certificate store, signs with SHA-256 and an RFC 3161 timestamp, verifies the signature, and removes the temporary certificate and PFX. When secrets are absent, signing is skipped and the files remain unsigned.

## Verify a release

After extracting the ZIP:

```powershell
Get-AuthenticodeSignature .\VentuSample.exe | Format-List Status, StatusMessage, SignerCertificate
```

Verify the GitHub attestation for the ZIP:

```powershell
gh attestation verify .\VentuSample-windows-x64.zip -R Ivan-VHS/VentuSample
```

A signature confirms publisher identity and file integrity; an attestation links the artifact to its build. Neither disables SmartScreen or antivirus scanning, and neither guarantees immediate reputation for a new or uncommon download.
