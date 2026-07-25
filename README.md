# docker-clone

A minimal container runtime built from scratch in C++, implementing the core mechanisms behind Docker: namespaces, cgroups, filesystem isolation, and (eventually) networking and image management.

This project is for learning purposes — understanding how containers actually work at the Linux kernel level, rather than treating Docker as a black box.

## Goals

Build a working (if minimal) container runtime that can:
- Isolate a process into its own PID, mount, UTS, network, and IPC namespaces
- Limit CPU, memory, and process count using cgroups
- Give a container its own root filesystem via `pivot_root`
- Support a basic layered image format
- Pull images from a container registry (OCI Distribution Spec)
- Provide container networking (veth pairs, bridge, NAT, port mapping)
- Expose a CLI similar to `docker run`, `docker ps`, `docker stop`, etc.

## Requirements

- Linux kernel with namespace and cgroups v2 support (developed on WSL2, kernel 6.6+)
- Root/sudo access (most namespace and cgroup operations require elevated privileges)
- `g++` / C++17 or later
- `make` (optional, if a Makefile is added later)

## Development Environment

Developed inside WSL2 on Windows. To verify your environment supports what this project needs:

```bash
uname -r                # should show a recent kernel, e.g. 6.6.x
ls /sys/fs/cgroup        # should list cgroup.controllers, memory.max, etc. (cgroups v2)
```

## Building

```bash
g++ -o container container.cpp
```

## Running

Namespace/cgroup operations require root:

```bash
sudo ./container
```

## Project Status

🚧 Early development. Currently implemented:

- [ ] Process isolation via `clone()` with `CLONE_NEWPID`, `CLONE_NEWUTS`, `CLONE_NEWNS`
- [ ] `pivot_root` for a real container root filesystem
- [ ] cgroups v2 resource limits (CPU, memory, pids)
- [ ] Network namespace + veth + bridge networking
- [ ] Layered image format
- [ ] Registry client (pull images from Docker Hub / OCI registries)
- [ ] CLI (`run`, `ps`, `stop`, `rm`, `images`, `pull`)
- [ ] Container lifecycle / state tracking
- [ ] Capabilities dropping, seccomp filters

## Roadmap

1. Namespaces + chroot/pivot_root — basic process isolation
2. cgroups — resource limits
3. Minimal image format — tarball-based root filesystems
4. Networking — veth pairs, bridge, NAT, port mapping
5. Registry client — pull real images from Docker Hub
6. CLI — wrap it all together

## Architecture Notes

Core Linux primitives this project relies on:

| Component | Mechanism |
|---|---|
| Process isolation | `clone()` / `unshare()` with namespace flags |
| Resource limits | cgroups v2 (`/sys/fs/cgroup`) |
| Filesystem isolation | `chroot`, `pivot_root`, OverlayFS |
| Networking | `veth` pairs, Linux bridge, `iptables`/NAT |
| Image layers | Content-addressable storage, OCI Image Spec |

## Disclaimer

This is an educational project, not a production container runtime. It intentionally skips or simplifies security hardening that real container runtimes (Docker, containerd, runc) implement.

## License

MIT