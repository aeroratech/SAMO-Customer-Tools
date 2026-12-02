# Local upstream references

`upstream/` contains unmodified upstream coding-style references and their
supporting examples and tool configuration. `upstream/SOURCE.json` records
source URLs, revision information and SHA-256 values for downloaded files.

The root `CODING_STYLE.md` is the SAMO Customer Tools adaptation used by this project. Project-adapted worked
examples are available at `tools/coding-style/`, matching the guide's links.
The active formatter settings follow their upstream copies; local header comments
use the SAMO Customer Tools name.

Other QGC configuration and workflow files remain in this reference directory:
QGC hooks and tools rely on QGC infrastructure and must not be executed as SAMO
build instructions. The local root AGENTS.md defines the applicable SAMO build,
English-language requirement and project-specific adaptations. The upstream
AGENTS.md is reference material and does not replace local instructions.

This is a snapshot of the guide's direct repository references, not a clone of
the upstream application or its complete build dependency graph. External Qt and MAVLink
website links remain links; no upstream application runtime dependency is introduced.
