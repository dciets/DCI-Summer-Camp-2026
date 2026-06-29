cargo build --release --target x86_64-unknown-linux-musl

cd ../obfuscate
python build_runner_from_file.py ../rust/target/x86_64-unknown-linux-musl/release/mitm-client
gcc  -O2 -fstack-protector-all -D_FORTIFY_SOURCE=3 -fstack-clash-protection -fcf-protection=full -fpie -pie -Wl,-z,relro -Wl,-z,now -Wl,-z,noexecstack -s -o mitm-client new_runner.c
strip --strip-unneeded mitm-client

cd ../public
mv ../obfuscate/mitm-client ./nanobot_communication