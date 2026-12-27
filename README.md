<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/readme/banner-dark.svg">
    <img src="docs/readme/banner-light.svg" alt="open-field" width="830">
  </picture>
</p>

<p align="center">Extra features for your OP-1 field, added to the firmware on your own unit.</p>

<p align="center">
  <a href="https://lap0573.github.io/open-field/">
    <picture>
      <source media="(prefers-color-scheme: dark)" srcset="docs/readme/install-dark.svg">
      <img src="docs/readme/install-light.svg" alt="Open the install page: lap0573.github.io/open-field" width="330">
    </picture>
  </a>
</p>

<p align="center">
  <a href="docs/guide.md">read the guide first</a> &nbsp;·&nbsp;
  <a href="#what-you-need">what you need</a> &nbsp;·&nbsp;
  <a href="#make-a-pack">make a pack</a>
</p>

<p align="center">
  <a href="builder/base-pack.json"><img alt="the current open-field release" src="https://img.shields.io/badge/dynamic/json?url=https%3A%2F%2Fraw.githubusercontent.com%2FLaP0573%2Fopen-field%2Fmain%2Fbuilder%2Fbase-pack.json&query=%24.release&label=open-field&color=3C6087&style=flat-square"></a>
  <img alt="for the OP-1 field on OS 1.7.3" src="https://img.shields.io/badge/OP--1_field-OS_1.7.3-8A653C?style=flat-square">
  <a href="LICENSE"><img alt="MIT licence" src="https://img.shields.io/badge/licence-MIT-A2A4A6?style=flat-square"></a>
</p>

<p align="center">
  <a href="https://ko-fi.com/loudfrog">
    <picture>
      <source media="(prefers-color-scheme: dark)" srcset="docs/readme/coffee-dark.svg">
      <img src="docs/readme/coffee-light.svg" alt="Buy me a coffee on Ko-fi" width="170">
    </picture>
  </a>
</p>

> [!WARNING]
> **At your own risk.** open-field changes your OP-1's firmware. A write that is interrupted or goes wrong can leave it unable to start for good ("bricked"), and custom firmware voids your warranty. Read [the guide](docs/guide.md) and [NOTICE.md](NOTICE.md) before you start.

> [!NOTE]
> **Unofficial.** open-field is not made, endorsed or supported by Teenage Engineering, and it's not affiliated with them.

## what you get

Packs are small files, one feature each. Tick the ones you want on [the install page](https://lap0573.github.io/open-field/), restart, and they're on your OP-1.

<div align="center">
<table>
  <tr>
    <td align="center" width="33%">
      <picture><source media="(prefers-color-scheme: dark)" srcset="docs/readme/pack-8-tracks-dark.svg"><img src="docs/readme/pack-8-tracks-light.svg" alt="" width="150"></picture><br>
      <b>8 tracks</b><br>
      <sub>Eight tape tracks instead of four.</sub>
    </td>
    <td align="center" width="33%">
      <picture><source media="(prefers-color-scheme: dark)" srcset="docs/readme/pack-fx-train-dark.svg"><img src="docs/readme/pack-fx-train-light.svg" alt="" width="150"></picture><br>
      <b>fx train</b><br>
      <sub>Up to four effects in a row on a sound.</sub>
    </td>
    <td align="center" width="33%">
      <picture><source media="(prefers-color-scheme: dark)" srcset="docs/readme/pack-sidechain-dark.svg"><img src="docs/readme/pack-sidechain-light.svg" alt="" width="150"></picture><br>
      <b>sidechain</b><br>
      <sub>One tape track ducks another, or ducks to the beat.</sub>
    </td>
  </tr>
</table>
</div>

<p align="center">And a bunch more packs from various makers, with more being released every day: effects, synths, drum engines, sequencers, workflows, quality-of-life changes and more. <a href="https://lap0573.github.io/open-field/#sec-packs">See them all on the install page.</a></p>

> [!IMPORTANT]
> **A pack is a program that can read and write the files on your OP-1.** Only install packs from people you trust. If one acts up, hold the help key (the speech bubble) while you switch on: your OP-1 starts without any packs, that one time.

## how it works

<table>
  <tr>
    <td width="33%" valign="top">
      <picture><source media="(prefers-color-scheme: dark)" srcset="docs/readme/step-1-dark.svg"><img src="docs/readme/step-1-light.svg" alt="1" width="32"></picture><br>
      <b>the loader</b><br>
      A small piece of code added once to the firmware file from your own OP-1. The install page does it in your browser. Nothing is uploaded.
    </td>
    <td width="33%" valign="top">
      <picture><source media="(prefers-color-scheme: dark)" srcset="docs/readme/step-2-dark.svg"><img src="docs/readme/step-2-light.svg" alt="2" width="32"></picture><br>
      <b>base.pack</b><br>
      The shared pack the others build on. It comes with the install and updates from the same page.
    </td>
    <td width="33%" valign="top">
      <picture><source media="(prefers-color-scheme: dark)" srcset="docs/readme/step-3-dark.svg"><img src="docs/readme/step-3-light.svg" alt="3" width="32"></picture><br>
      <b>packs</b><br>
      One file per feature. Copy it on to add it, delete it to take it off.
    </td>
  </tr>
</table>

With open-field on, the start screen shows the OS version and your release, for example `1.7.3 - open-field 0.33`.

## what you need

- An OP-1 field on OS **1.7.3** or **1.7.3+1**.
- A USB cable that carries data.
- Chrome or Edge on Windows, Chrome on a Mac, a Chromium browser on Linux. A Mac or Linux needs a few more tools, and [the guide](docs/guide.md#what-you-need) lists them.

You can easily [switch back to stock firmware](docs/guide.md#the-way-back-to-the-original-firmware) with an official firmware file: the install saves a copy of your own, so keep it somewhere safe. An official update puts stock firmware back too, and it may move you to a later OS version that open-field doesn't support yet, so skip updates while you want to keep it. Never take OS 1.7.6: it changes the bootloader for good, and a unit that has been on it can't take open-field at all.

What has been tried, and on which setups, is in [what's tested](docs/tested.md).

## make a pack

Packs are written in C++ against the base. Start with [a first pack](docs/first-pack.md). The rest is in [the docs](docs/README.md): [the base](docs/base.md), [packs](docs/packs.md), [methods](docs/methods.md), [firmware interfaces](docs/firmware-interfaces.md) and [the catalog](docs/catalog.md), which is how your pack gets onto the install page.

Sending a change: [CONTRIBUTING.md](CONTRIBUTING.md). Coding assistants: [AGENTS.md](AGENTS.md).

## thanks

<!-- thanks:start (a script writes this row; do not edit it by hand) -->
<p>
  <a href="https://github.com/9m6ck5g5sd-spec"><img src="https://github.com/9m6ck5g5sd-spec.png?size=96" width="48" height="48" alt="9m6ck5g5sd-spec" title="9m6ck5g5sd-spec"></a>
  <a href="https://github.com/agileadam"><img src="https://github.com/agileadam.png?size=96" width="48" height="48" alt="agileadam" title="agileadam"></a>
  <a href="https://github.com/akadanieljoshua"><img src="https://github.com/akadanieljoshua.png?size=96" width="48" height="48" alt="akadanieljoshua" title="akadanieljoshua"></a>
  <a href="https://github.com/atticusmas"><img src="https://github.com/atticusmas.png?size=96" width="48" height="48" alt="atticusmas" title="atticusmas"></a>
  <a href="https://github.com/bengorilla"><img src="https://github.com/bengorilla.png?size=96" width="48" height="48" alt="bengorilla" title="bengorilla"></a>
  <a href="https://github.com/BHPirkle"><img src="https://github.com/BHPirkle.png?size=96" width="48" height="48" alt="BHPirkle" title="BHPirkle"></a>
  <a href="https://github.com/booboono1"><img src="https://github.com/booboono1.png?size=96" width="48" height="48" alt="booboono1" title="booboono1"></a>
  <a href="https://github.com/dzwerg"><img src="https://github.com/dzwerg.png?size=96" width="48" height="48" alt="dzwerg" title="dzwerg"></a>
  <a href="https://github.com/erhenius"><img src="https://github.com/erhenius.png?size=96" width="48" height="48" alt="erhenius" title="erhenius"></a>
  <a href="https://github.com/fanko89"><img src="https://github.com/fanko89.png?size=96" width="48" height="48" alt="fanko89" title="fanko89"></a>
  <a href="https://github.com/galfaroth"><img src="https://github.com/galfaroth.png?size=96" width="48" height="48" alt="galfaroth" title="galfaroth"></a>
  <a href="https://github.com/graynewetzky"><img src="https://github.com/graynewetzky.png?size=96" width="48" height="48" alt="graynewetzky" title="graynewetzky"></a>
  <a href="https://github.com/ha1dcre"><img src="https://github.com/ha1dcre.png?size=96" width="48" height="48" alt="ha1dcre" title="ha1dcre"></a>
  <a href="https://github.com/hasis"><img src="https://github.com/hasis.png?size=96" width="48" height="48" alt="hasis" title="hasis"></a>
  <a href="https://github.com/Hired-Goons"><img src="https://github.com/Hired-Goons.png?size=96" width="48" height="48" alt="Hired-Goons" title="Hired-Goons"></a>
  <a href="https://github.com/hooligan333"><img src="https://github.com/hooligan333.png?size=96" width="48" height="48" alt="hooligan333" title="hooligan333"></a>
  <a href="https://github.com/iofthebehodler"><img src="https://github.com/iofthebehodler.png?size=96" width="48" height="48" alt="iofthebehodler" title="iofthebehodler"></a>
  <a href="https://github.com/JackLear"><img src="https://github.com/JackLear.png?size=96" width="48" height="48" alt="JackLear" title="JackLear"></a>
  <a href="https://github.com/jessePfammatter"><img src="https://github.com/jessePfammatter.png?size=96" width="48" height="48" alt="jessePfammatter" title="jessePfammatter"></a>
  <a href="https://github.com/JohnnosRepos"><img src="https://github.com/JohnnosRepos.png?size=96" width="48" height="48" alt="JohnnosRepos" title="JohnnosRepos"></a>
  <a href="https://github.com/kimoin"><img src="https://github.com/kimoin.png?size=96" width="48" height="48" alt="kimoin" title="kimoin"></a>
  <a href="https://github.com/kingof9x"><img src="https://github.com/kingof9x.png?size=96" width="48" height="48" alt="kingof9x" title="kingof9x"></a>
  <a href="https://github.com/klaut"><img src="https://github.com/klaut.png?size=96" width="48" height="48" alt="klaut" title="klaut"></a>
  <a href="https://github.com/krikorparis"><img src="https://github.com/krikorparis.png?size=96" width="48" height="48" alt="krikorparis" title="krikorparis"></a>
  <a href="https://github.com/Mainmeat"><img src="https://github.com/Mainmeat.png?size=96" width="48" height="48" alt="Mainmeat" title="Mainmeat"></a>
  <a href="https://github.com/matmat3001"><img src="https://github.com/matmat3001.png?size=96" width="48" height="48" alt="matmat3001" title="matmat3001"></a>
  <a href="https://github.com/mdunlap"><img src="https://github.com/mdunlap.png?size=96" width="48" height="48" alt="mdunlap" title="mdunlap"></a>
  <a href="https://github.com/midnightops94"><img src="https://github.com/midnightops94.png?size=96" width="48" height="48" alt="midnightops94" title="midnightops94"></a>
  <a href="https://github.com/misterairplane"><img src="https://github.com/misterairplane.png?size=96" width="48" height="48" alt="misterairplane" title="misterairplane"></a>
  <a href="https://github.com/mmockett"><img src="https://github.com/mmockett.png?size=96" width="48" height="48" alt="mmockett" title="mmockett"></a>
  <a href="https://github.com/neutralinsomniac"><img src="https://github.com/neutralinsomniac.png?size=96" width="48" height="48" alt="neutralinsomniac" title="neutralinsomniac"></a>
  <a href="https://github.com/Reverdy-Carrasco"><img src="https://github.com/Reverdy-Carrasco.png?size=96" width="48" height="48" alt="Reverdy-Carrasco" title="Reverdy-Carrasco"></a>
  <a href="https://github.com/Rphljng"><img src="https://github.com/Rphljng.png?size=96" width="48" height="48" alt="Rphljng" title="Rphljng"></a>
  <a href="https://github.com/seajaysec"><img src="https://github.com/seajaysec.png?size=96" width="48" height="48" alt="seajaysec" title="seajaysec"></a>
  <a href="https://github.com/shiibe"><img src="https://github.com/shiibe.png?size=96" width="48" height="48" alt="shiibe" title="shiibe"></a>
  <a href="https://github.com/slowmagic222"><img src="https://github.com/slowmagic222.png?size=96" width="48" height="48" alt="slowmagic222" title="slowmagic222"></a>
  <a href="https://github.com/sxvghd"><img src="https://github.com/sxvghd.png?size=96" width="48" height="48" alt="sxvghd" title="sxvghd"></a>
  <a href="https://github.com/THRPYTHRPY"><img src="https://github.com/THRPYTHRPY.png?size=96" width="48" height="48" alt="THRPYTHRPY" title="THRPYTHRPY"></a>
  <a href="https://github.com/vehka"><img src="https://github.com/vehka.png?size=96" width="48" height="48" alt="vehka" title="vehka"></a>
</p>
<!-- thanks:end -->

And everyone who sent a report or an idea. Code and ideas from other projects: [THIRD-PARTY.md](THIRD-PARTY.md).

<p align="center"><sub><a href="LICENSE">MIT licence</a> · no firmware and nothing of Teenage Engineering's in this repository (<a href="docs/README.md#what-is-not-in-this-repository">what that means</a>, <a href="docs/checking.md">how it's checked</a>)</sub></p>
