# PRD Visual Layout Implementation

References: docs/requirement/PRD.md and its Connect image, Collect Logs and Support wireframes.

- Match the white application surface, bold product heading, right-aligned Git version,
  thin divider, three chevron-separated steps, pale blue illustration and rounded controls.
- Connect: illustration first, centered title and instruction, left-aligned status panel,
  Troubleshooting at bottom left and Next at bottom right. Keep the PRD-correct upper
  housing left-rear USB routing, not the incorrect cable origin in the style mockup.
- Collect Logs: centered heading, four-stage checklist, task progress, fixed navigation.
- Support: email, issue, attachment, local export tools, visible purpose/consent section;
  primary email action stays disabled until consent. Existing backend gates remain intact.
- Preserve the Windows native frame/title bar and system buttons. Use screen work area
  including native frame margins so taskbars and scaled displays do not cover navigation.
- Keep navigation and an application status bar outside page scrolling. Use logical pixels,
  font-relative theme sizing, native text rendering, wrapping content and keyboard focus.
- Verify layout bounds and illustration/title order in smoke tests; exercise compact and
  scaled layouts and inspect rendered screenshots. Windows native-frame qualification
  still requires an actual Windows desktop.

## Reference fidelity refinement

Use the Connect reference panel aspect ratio (900:312) without compressing the
illustration height. The embedded connection illustration follows the supplied
shaded hardware/laptop artwork, with the cable corrected to the upper-housing
left-rear port. Labels remain translated QML text. Disconnected-only plug and
cable motion remain QML animations, with the reduced-motion alternative.

Collect Logs and Support use the smaller header/numbered-step treatment in their
900 by 560 wireframes; Connect retains its larger chevron treatment. Non-pill
actions use the reference 36-pixel height, and the support heading matches the
wireframe. Additional consent content scrolls above the fixed navigation.

Verification: rebuild embedded resources, run all CTest workflows including scaled
layouts, and inspect Connect, Collect Logs and Support captures. This refinement
does not change collection, archive or sharing behavior.
