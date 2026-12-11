# The Blast Doors web page

The Blast Doors page from Fiends.com, the later home of Fred's Friends, Inc., saved from the Wayback Machine on 11 December 2026. To see it, download this folder and open `index.html`. GitHub only shows its HTML code, but there's a [picture of the whole page](../docs/website-full.png).

| Path | Contents |
|---|---|
| `index.html` | The page as captured on 28 September 2013, changed to work offline. The ads, Google Analytics, menu rollovers and links to pages that aren't saved here are gone, and the download links go to the Wayback Machine. |
| `pages/` | Untouched HTML: that page, three 2001 captures of its predecessor `Blast.stm`, the registration page from 2001 and 2002, and the BD2 playtest page (`BDtesters`) from 8 May and 8 October 1999. Some of these still contain the ad and tracking scripts. |
| `images/` | Screenshots, thumbnails, the Militech logo, the background and the menu buttons. |
| `SOURCES.tsv` | Source URL, capture time and SHA-256 of every saved file, and of the four installers below. |

Every file except the 2013 page was checked against the Wayback Machine's own checksum. No checksum was looked up for that page. Many images come from earlier captures than the page, mostly 2002 to 2005, because that's when they were archived.

## The installers

The page links to four installers. They aren't in this repository, because every file inside them is already in [`original/`](../original/), byte for byte.

| File | The page says | Contains |
|---|---|---|
| `blastse2.exe` | 1.1b, last update 7/1/97 | 1.1b. The exe is dated 9 September 1997. |
| `BD2_5-13-99.exe` | 2.02 Full | The version I call 2.01, because the program shows "Network v2.01". [Why](../CHANGELOG.md#201-or-202) |
| `BD2_fix6.exe` | Upgrade to 2.03 | Four changed files. |
| `BD2_fix7.exe` | Upgrade to 2.04 | Five changed files, stored under `Blast/`. |

## Terms

The page, its images and the two pictures of it in `docs/` are copyright Fred's Friends, Inc. and Fiends.com, and aren't covered by the repository's Apache License. See [NOTICE](../NOTICE).
