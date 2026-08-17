# Hardware smoke test

This checklist is intentionally split into a read-only inspection and a separately
confirmed write. Never run `erase-flash`: the AI Passport identity is stored in the
protected `cardid` region at `0x356000..0x359fff`.

## 1. Read-only inspection

1. Connect one AI Passport over USB and identify the new `/dev/cu.usbmodem*` port.
2. Run `esptool.py --chip esp32c3 -p PORT chip_id` and confirm ESP32-C3.
3. Back up the identity region before any write:

   ```bash
   esptool.py --chip esp32c3 -p PORT read_flash 0x356000 0x4000 cardid-backup.bin
   ```

4. Verify the backup is exactly 16,384 bytes and retain its SHA-256 checksum.
5. Stop and request explicit confirmation for the flash operation.

## 2. Flash after confirmation

For the normal FoloToy landing-page flow, select only
`answer-book-firmware-v0.1.3-esp32c3-web.bin` and write it at `0x0`. The file
ends before `0x356000`; do not enable a full-chip erase.

For command-line development, write the bootloader, partition table, and app
below the identity region, then write only the resource pack at `0x360000`.
Crossing the identity region with a sparse list of explicit segments is safe;
never write or erase `0x356000..0x359fff` itself.

```bash
esptool.py --chip esp32c3 -p PORT -b 460800 \
  --before default_reset --after hard_reset write_flash \
  --flash_mode dio --flash_freq 80m --flash_size detect \
  0x0 bootloader.bin \
  0x8000 partition-table.bin \
  0x10000 answer_book_firmware.bin \
  0x360000 answer_book_assets.bin
```

## 3. Acceptance checks

- Boot reaches the jewel-blue Answer Book idle screen.
- Idle and answer screens both read `按住右侧任意按键`.
- Each of the three right-side buttons starts listening while held.
- The microphone body and purple-gold halos visibly strengthen with speaking volume.
- No progress bar or separate level bars appear on the listening screen.
- Releasing before 2.0 seconds shows `你的问题太短了 / 请按住重试`.
- Holding at least 2.0 seconds but staying below the voice threshold shows the same retry state.
- A valid question triggers the page-turn animation, then reveals one answer.
- Five consecutive valid questions do not immediately repeat an answer.
- The device remains fully offline and still boots correctly after a power cycle.
- With no button activity, the backlight turns off after 60 seconds; the next press only wakes it.
