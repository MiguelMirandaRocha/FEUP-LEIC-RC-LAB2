# Computer Networks Lab 2 Project Plan

FTP download application in C (Part 1) and configuration and analysis of a network (Part 2).
Bench 7 (`Y` = 7). Tick a box only once the item is implemented and tested.

| Deadline | Deliverable |
|---|---|
| 11 December 2026 | Download application code |
| Last class before the presentation | Individual 15-minute quiz |
| 14-18 December 2026 | Presentation and demonstration |
| 23 December 2026 | Final report |

## 1. Download Application (Part 1)

`download ftp://[<user>:<password>@]<host>/<url-path>`: one file, RFC 959 + RFC 1738.
Code in `src/` (`url.c`, `ftp.c`, `main.c`); `make` builds `bin/download`.

- [x] Parse the URL; anonymous login when there are no credentials; file name = last path component.
- [x] Resolve the host with `gethostbyname()` and open the control connection to port 21.
- [x] Read full replies, including multi-line ones (`220-` ... `220 `).
- [x] Login: `220` → `USER` → (`331` → `PASS`) → `230`; then `TYPE I`.
- [x] `PASV` → parse `227`, port = `p1 * 256 + p2`; open the data connection.
- [x] `RETR` (`1xy`) → save to the CWD until the server closes → `226` → `QUIT`.
- [x] On failure print the failing phase, close the sockets and remove the partial file.
- [x] Test: usage, invalid URLs, unknown host, wrong password, missing file.
- [x] Test: `ftp.up.pt` README (multi-line greeting, equal to `curl`), 16 MB `ls-lR.gz` (same SHA-256), `ftp.bit.nl` 100 MB (104857600 bytes).
- [x] AddressSanitizer/UBSan build with no errors.
- [ ] Test on the tux: NetLab server, anonymous and `rcom:rcom` (after Exp 6 setup); optionally Valgrind.
- [ ] Submit the code on Moodle (11 December).

Notes: `test.rebex.net` resets the connection after `PASS` from outside networks (`curl` too).
`arch-0.8-base-i686.iso` is no longer on `ftp.up.pt` (550).

## 2. Network Experiments (Part 2)

For each experiment: save the Wireshark logs and commands under `logs/exp<N>/`, then answer the guide questions.

- [ ] Exp 1: IP network (tux73 `172.16.70.1`, tux74 `172.16.70.254`); ARP and ping.
- [ ] Exp 2: `bridge70` and `bridge71`; tux72 `172.16.71.1`; broadcast domains.
- [ ] Exp 3: tux74 as a Linux router (`172.16.71.253` on if_e2); routes and forwarding.
- [ ] Exp 4: router RC, static routes, ICMP redirects, with and without NAT.
- [ ] Exp 5: DNS (`10.227.20.3`) on the three tuxes.
- [ ] Exp 6: download with the application, TCP analysis, two simultaneous downloads.

## 3. Presentation

- [ ] One checklist that rebuilds the Exp 6 topology.
- [ ] Rehearse with different IP addresses for the bridges.
- [ ] Rehearse the download from the NetLab server.

## 4. Report (8 pages A4 maximum, 11 pt)

- [ ] Title, authors, summary and introduction.
- [ ] Part 1: application architecture and a successful download with Wireshark captures.
- [ ] Part 2: architecture, objectives, commands, logs and answers for each experiment.
- [ ] Conclusions, references, annexes (commands and logs).
- [ ] Submit on Moodle (23 December).
