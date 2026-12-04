# Sideload signing key (public on purpose)

`sideload.keystore` signs the APKs that CI publishes to GitHub Releases, so that each new build installs
over the previous one on your phone (Android only allows upgrades signed with the same key).

It is **not a secret** and must never be used for a Play Store upload: the password is `novacity-sideload`,
alias `novacity`, and anyone can read both here. It works exactly like Android's public debug key.

For a store release, create a private key and add it as repository secrets
`ANDROID_KEYSTORE_BASE64`, `ANDROID_KEYSTORE_ALIAS` and `ANDROID_KEYSTORE_PASSWORD`; the workflow uses those
instead when they exist.
