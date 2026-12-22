# cake-stats

**cake-stats** is a web interface that shows live statistics of *Common Applications Kept Enhanced* (CAKE), the queueing discipline that Linux and OpenWrt use for *smart queue management* (SQM). It reads the output of the `tc` utility, keeps a short history in memory, and sends every update to the browser. The program is a single static binary without runtime dependencies, so it can run on the router itself.

<p align="center">
  <img src="img/how-it-looks-like-desktop-001.png" alt="Statistics of one CAKE instance with four tins" width="800">
  <br>
  <em>Statistics of one CAKE instance with four tins</em>
</p>

## Contents

- [Features](#features)
- [Requirements](#requirements)
- [Installation](#installation)
  - [OpenWrt](#openwrt)
  - [Linux with systemd](#linux-with-systemd)
  - [Removal](#removal)
- [Usage](#usage)
  - [Options](#options)
  - [Web interface](#web-interface)
  - [HTTP API](#http-api)
- [Design](#design)
  - [Interface names](#interface-names)
  - [Multi-queue CAKE](#multi-queue-cake)
  - [Direction](#direction)
- [Development](#development)
- [Limitations](#limitations)
- [See also](#see-also)
- [License](#license)

## Features

- Every CAKE instance is found automatically, whatever its interface is called and however many other queueing disciplines exist.
- All fields that `tc -s qdisc` prints for CAKE are shown, both in total and per *tin*, the name that CAKE gives to a priority class.
- Throughput, latency and drops are drawn as graphs. The server keeps the history, so it survives a reload of the page.
- The page contains its own scripts, styles and font. It works without Internet access, and under any path of a reverse proxy.

## Requirements

- A 64-bit x86 or ARM processor (`x86_64` or `aarch64`)
- Linux with the `sch_cake` module, which is packaged as `kmod-sched-cake` on OpenWrt
- The `tc` utility from iproute2
- A web browser released in 2023 or later

## Installation

The installer downloads the latest release for the processor of the device, and sets up a service that starts at boot. Binaries can also be downloaded from the [releases page](https://github.com/galpt/cake-stats/releases).

### OpenWrt

```sh
git clone https://github.com/galpt/cake-stats
cd cake-stats
sh install.sh
```

The port and the time between polls can be chosen during installation:

```sh
sh install.sh --port 8080 --interval 500ms
```

The default `git` package of some OpenWrt versions does not support HTTPS. The `git-http` and `ca-bundle` packages add it:

```sh
opkg update
opkg install git-http ca-bundle
```

The installation can be checked at any time, for example after a reboot:

```sh
sh verify-openwrt-install.sh
```

### Linux with systemd

```sh
sudo sh install.sh
```

On a system with neither procd nor systemd, only the binary is installed.

### Removal

```sh
sh uninstall.sh
```

The `--force` option skips the confirmation.

## Usage

The web interface is at `http://<device-ip>:11112` by default.

### Options

| Option | Default | Description |
|--------|---------|-------------|
| `-host` | `0.0.0.0` | Address to listen on. The value `::` accepts IPv6 as well as IPv4. |
| `-port` | `11112` | TCP port to listen on |
| `-interval` | `100ms` | Time between polls, at least 10 ms. The installer sets it to one second. |
| `-history` | `300` | Number of samples to keep per CAKE instance |
| `-version` | | Print the version and exit |

The history covers the interval multiplied by the number of samples. It is 30 seconds long with the default options, and five minutes long at an interval of one second.

### Web interface

Each CAKE instance has a card with three small graphs, its configuration, its totals and a table of its tins. Selecting the graphs opens the full history.

<p align="center">
  <img src="img/how-it-looks-like-desktop-002.png" alt="History of throughput, latency and dropped packets" width="800">
  <br>
  <em>History of throughput, latency and dropped packets</em>
</p>

<p align="center">
  <img src="img/how-it-looks-like-mobile-001.png" alt="Statistics on a small screen" width="280">
  <img src="img/how-it-looks-like-mobile-002.png" alt="History on a small screen" width="280">
  <br>
  <em>Statistics and history on a small screen</em>
</p>

The latency graph shows the highest delay of any tin. If `tc` fails, the page displays the reason and keeps the last known values.

### HTTP API

| Endpoint | Description |
|----------|-------------|
| `GET /` | Web interface |
| `GET /api/stats` | Latest statistics in JSON |
| `GET /api/history` | Samples of every CAKE instance in JSON, by `id` |
| `GET /events` | Stream of server-sent events, each with the content of `/api/stats` |

The `id` of an instance is the name of its interface. If CAKE is attached to a class of another queueing discipline, the class follows after a space, as in `eth0 1:10`.

## Design

The program is written in [Bober](https://bober-lang.dev), and consists of small modules in `src`:

- `main` – connects the other modules;
- `options` – reads the command line;
- `tc` – runs `tc`;
- `parser`, `header` and `body` – convert the output to data;
- `link` – asks the kernel which interfaces carry redirected ingress traffic;
- `history` – derives rates and keeps the samples;
- `monitor` – polls `tc` and publishes the results;
- `server`, `hub` and `json` – answer HTTP requests and stream events;
- `web` – builds the page from the files in `web/assets`;
- `types` and `units` – define the data and convert quantities.

### Interface names

The kernel allows up to 15 bytes in the name of an interface, and rejects only `/`, `:`, white space, `.` and `..`. A name such as `parent`, `ingress` or `<b>` is therefore valid. The parser identifies the name by its position, so a name cannot be mistaken for a keyword. Names with invalid UTF-8 or invisible characters are shown with escape sequences, e.g., `\xff`.

### Multi-queue CAKE

The `cake_mq` queueing discipline runs one CAKE instance per hardware queue. These are merged into a single card: counters and memory are added, while the longest delay and the largest packet are kept.

### Direction

CAKE can only shape the traffic that leaves an interface. Incoming traffic is usually redirected to an *intermediate functional block* (IFB), a virtual interface with a CAKE instance of its own. An instance is labelled as ingress if it has the `ingress` option, or if the kernel reports that its interface is an IFB.

## Development

[Bober](https://bober-lang.dev) is required to build the program, and Node.js to test the scripts of the web interface.

```sh
bober build -release -o cake-stats src/main.bob
bober check src
bober test src
node --test web/tests/*.test.js
```

A binary for an ARM router can be built on any computer:

```sh
bober build -release -target arm64-linux -o cake-stats src/main.bob
```

The option `-baseline` supports x86 processors from before 2009. The version that the program prints is the content of `src/version.txt`, which the release workflow sets.

Apart from the standard library of Bober, the program has no dependencies. The web interface includes [uPlot](https://github.com/leeoniya/uPlot) and the [JetBrains Mono](https://www.jetbrains.com/lp/mono/) font, whose licenses are in `web/assets/vendor`. Contributions should not add further dependencies without need.

## Limitations

- There is no authentication or encryption. The port should be reachable only from a trusted network, or through a reverse proxy that provides both.
- Bober compiles only for 64-bit x86 and ARM, so there are no binaries for MIPS, 32-bit ARM or 32-bit x86. [Version 1.0.31](https://github.com/galpt/cake-stats/releases/tag/v1.0.31), written in Go, supports these.
- The history is kept in memory, and is lost when the program stops.

## See also

- [CAKE](https://www.bufferbloat.net/projects/codel/wiki/Cake/) at the Bufferbloat project
- [SQM](https://openwrt.org/docs/guide-user/network/traffic-shaping/sqm) in the OpenWrt documentation
- [tc-cake(8)](https://man7.org/linux/man-pages/man8/tc-cake.8.html), the manual page of CAKE

## License

cake-stats is available under the [MIT License](LICENSE).
