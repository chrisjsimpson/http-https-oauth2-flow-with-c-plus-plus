# HTTP/HTTPS oauth flow with C++

Any oAuth 2.0 provider will work with this code, tested with Authentik.

Validate OAuth 2.0 flow with C++ Useful for testing OAuth flows for client applications needing a tiny local temporary authenticator on localhost leaning on the browser for webauthn.

See

- `./setup.sh`
- `./setup-mingw-openssl.sh` // For Windows openssl support

```shell
sudo apt install libssl-dev
```

> undefined reference to `OPENSSL_thread_stop'

## Compiling and Running

```bash
./build-linux-target.sh
./build-windows-target.sh
```

To run the Linux version:
```bash
./server
```

To run the Windows version on Linux using Wine:
```bash
wine server.exe
```

# Validation

```bash
./validate-windows-builds-and-runs.sh
``` 
