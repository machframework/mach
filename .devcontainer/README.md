# Codespaces development image

The Codespaces environment uses the public image `ghcr.io/machframework/mach-codespaces:latest`.

## First-time setup for maintainers

1. Merge the devcontainer changes into `main`. The **Publish Codespaces image** workflow builds the image and publishes it to GHCR.
2. Open the `mach-codespaces` package under the `machframework` organization.
3. In the package settings, change visibility to **Public** so visitors can pull the image without authenticating.
4. Confirm the package is linked to the `machframework/mach` repository.

GHCR packages are private by default when first published. The image must be public before the Codespaces badge can be used by visitors.

## Image updates

The workflow rebuilds the image when a Mach release is published and on a weekly schedule. It installs the latest stable Mach CLI package and caches the Boost source archive used by the repository's CMake dependency setup.

## Usage and cost

Public GHCR container image storage and bandwidth are currently free under GitHub's published policy. GitHub may change that policy with advance notice.

Codespaces compute and storage are billed to the account that owns each Codespace. Personal GitHub accounts have included monthly usage; organization and enterprise accounts do not receive the same free Codespaces quota. Visitors may incur charges if they exceed their included allowance or use a paid account without a free quota. See [GitHub Codespaces billing](https://docs.github.com/en/billing/concepts/product-billing/github-codespaces).
