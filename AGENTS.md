# Project Guidelines

## Git Commits
- Commit every feature or change once it is implemented and verified (at the end of each agent turn that modifies files).
- Keep commits focused and reference the relevant GitHub issue number(s) when applicable (e.g., `fw: ... (#8)`).
- Push to the active branch (`origin/firmware_dev` during firmware bring-up) once the user requests or expects it.

## GitHub Issues
- As each feature is implemented, tick off the completed checklist items (`- [x]`) in the corresponding GitHub issue(s).
- Leave issues open until verified on hardware when hardware verification is required.
- Whenever writing temporary or placeholder code that will be replaced later (e.g., direct register writes before pin macros exist, temporary timestamp sources, or functions waiting to be moved into another module), add a `TODO(#<issue>): ...` comment in the firmware AND post a note on the relevant GitHub issue(s) so it gets updated later.
