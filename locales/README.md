# Interface translations

The release executable includes all bundled language catalogs as resources, including in single-file installations. FluidCursor also automatically discovers flat UTF-8 JSON files in the `locales` folder beside the executable at startup. Each filename is its language tag (for example `es.json` or `pt-BR.json`). Copy `en.json`, change `__name` to the language's native name, and translate values (not keys). Use ordinary JSON escaping for line breaks, backslashes and quotes. Keep the `%d` placeholders in duration/node labels unchanged. External files may override entries in bundled catalogs or add new languages. Missing or invalid entries use the bundled translation where one exists, otherwise English.

Select a language in the Settings sidebar, or choose automatic to follow Windows' interface language. Selection is saved in `config.json` (`language`), not coupled to visual presets. Restart to discover newly added catalogs. No engine recompilation or network access is required.

Before submitting a translation, verify the three Settings tabs and the tray menu at your display scaling. Short control labels work best; descriptive tooltips can be longer. The text fitting helper permits line wrapping and moderate font scaling, but arbitrarily long labels may still exceed space.

After building, run `.\test_localization.ps1`. The Windows CI job checks both built-in and external catalogs and measures every Settings text field at 100%, 125%, 150% and 200% scaling.
