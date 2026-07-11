<!-- VENDORED from /Users/sat/red-iris-nodered/commands.md (Red Iris glasses/Node-RED contract).
     This is the mirror source for the CoreInk Piranesi app. Regenerate rediris_commands.h via tools/gen_rediris_commands.py after edits. -->

# Red Iris `/control` commands

All issued as `GET http://kulfi:1880/control?cmd=<value>`. Response body is a
short plain-text line shown directly on the glasses.

## Home Assistant

| `cmd`           | What it does                                | Default target          | Reply on success |
|-----------------|---------------------------------------------|-------------------------|------------------|
| `lights_off`    | `light.turn_off` on the lights group        | `light.all_lights`      | `OK: lights off` |
| `lights_on`     | `light.turn_on` on the lights group         | `light.all_lights`      | `OK: lights on`  |
| `lock_doors`    | `lock.lock` on the locks group              | `lock.front_door`       | `OK: locked`     |
| `unlock_doors`  | `lock.unlock` on the locks group            | `lock.front_door`       | `OK: unlocked`   |
| `goodnight`     | `scene.turn_on` on the goodnight scene      | `scene.goodnight`       | `OK: goodnight`  |
| `morning`       | `scene.turn_on` on the morning scene        | `scene.morning`         | `OK: morning`    |

Targets are baked into each `api-call-service` node — open the node in
Node-RED and edit the `entity_id` in the Data field to point at your
real entities/groups/scenes.

## Piranesi DISPATCH

Each issues `POST http://piranesi:18795/dispatch` with a JSON body. Reply
shows the queued job ID (first 8 chars) on success, or the failure reason.

| `cmd`             | Dispatch body                                                          | Reply on success                       |
|-------------------|------------------------------------------------------------------------|----------------------------------------|
| `rebuild_wiki`    | `{"job_type": "rebuild_wiki"}`                                         | `Queued: rebuild_wiki (job xxxxxxxx)`  |
| `sort_mail`       | `{"job_type": "sort_mail"}`                                            | `Queued: sort_mail (job xxxxxxxx)`     |
| `gateway_diag`    | `{"job_type": "gateway_diagnostics"}`                                  | `Queued: gateway_diag (job xxxxxxxx)`  |
| `discord_update`  | `{"job_type": "discord_update_request"}`                               | `Queued: discord_update (job xxxxxxxx)`|
| `routine:<name>`  | `{"job_type": "manual_routine", "params": {"routine_name": "<name>"}}` | `Queued: routine:<name> (job xxxxxxxx)`|

### `routine:` examples
- `routine:evening_check`
- `routine:morning_brief`
- `routine:gateway_health`

The part after the colon is passed verbatim as `routine_name`.

## Failure replies

| Situation                                | Reply                                  |
|------------------------------------------|----------------------------------------|
| Unknown `cmd` value                      | `Failed: unknown cmd`                  |
| `routine:` with no name                  | `Failed: routine name missing`         |
| Piranesi reachable, returned non-2xx     | `Failed: <cmd> (<error from body>)`    |
| Piranesi unreachable / timeout           | `Failed: <cmd> (unreachable)`          |
| HA service-call failure                  | (HA contrib node logs to Node-RED debug; reply is still `OK:` — for stricter handling, wire a catch node) |

## Adding a command

See "Adding a new command" in `README.md`. Mechanically:

1. Add a rule to the `route by bucket` switch node and bump its outputs.
2. Wire the new output to either an `api-call-service` (HA) or a function +
   `pir_dispatch_request` (Piranesi).
3. End in a change-node that sets `msg.payload` to the short text reply,
   wired into the shared `200 text` (`control_response`) http-response node.
