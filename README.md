# Matter

Unified matter system for Unreal Engine 5.8: foundational types, core
definitions, gameplay tag registration, multi-stage refinement, linear form
transformation, generic composition, schema-driven visual mapping, and editor
pipelines — all in one plugin.

## Part of ProjectTheForge

This plugin is a git submodule of
[ProjectTheForge](https://github.com/tsfarizi/ProjectTheForge), the main
Unreal Engine 5.8 project that aggregates plugins via `.gitmodules`. The
project itself contains exactly one matter-related submodule:

| Path            | Repository                                  |
|-----------------|---------------------------------------------|
| `Plugins/Matter` | https://github.com/tsfarizi/Matter          |

For the full architecture, see the
[ProjectTheForge README](https://github.com/tsfarizi/ProjectTheForge#readme).

## Modules

The plugin is split into 10 modules, each preserving the separation of
concerns that previously lived in their own plugin:

### Runtime

| Module                | Responsibility                                              |
|-----------------------|-------------------------------------------------------------|
| `PrimalTypes`         | Foundational USTRUCTs: `FPhysicalInfo`, `FStatRange`, `FStatModifier`, `FQualityState`, `FResourcePool`, `FRegenerationRate`, `FDamageInfo` |
| `MatterCore`          | `UMatterDefinition`, `UMatterExtension`, `UMatterCoreExtension`, `UMatterTagLibrary`, `UMatterCatalog`, Mass fragments (`FMatterPhysicalFragment`, `FMatterStatFragment`, `FMatterFormFragment`, `FRefinedSpec`), mass tags |
| `MatterSystem`        | `UMatterTrait` (agnostic extension executor) + native gameplay tag registration at module startup |
| `MatterRefinery`      | `UMatterRefineryExtension`, `UMatterRefineryProcessor`, refinery fragments/tags, multi-stage refinement with FRefinedSpec output |
| `MatterTransformation`| `UMatterTransformationExtension`, `UMatterTransformationProcessor`, linear form progression (Raw → Industrial) |
| `MatterComposition`   | `UMatterCompositionExtension`, `UCompositionProcessor`, generic composition system for assembling parts into products |
| `MatterVisual`        | `UMatterVisualSchema`, `UMatterVisualSubsystem`, `UMatterVisualDeveloperSettings`, `UMatterVisualProcessor`, `UMatterVisualTrait`, visual fragment |
| `MatterEvents`        | `UMatterEventSubsystem`, event bus for matter lifecycle (spawn/despawn/form-change/quality-change/refinement-completed) |

### Editor (loaded only in editor builds)

| Module                       | Responsibility                                  |
|------------------------------|-------------------------------------------------|
| `MatterCoreEditor`           | `UMatterDefinitionFactory`, `UMatterGenerationPipeline`, asset type actions (catalog → assets) |
| `MatterRefineryEditor`       | `UMatterRefineryDefinitionFactory` + hooks for the core-asset-created pipeline |
| `MatterTransformationEditor` | `UMatterTransformationDefinitionFactory` + hooks for the core-asset-created pipeline |
| `MatterEditorUI`             | Slate UI: `SMatterFactoryConfigWidget`, batch generator, asset-creation dialog |

## Module dependency graph (Runtime)

```
PrimalTypes  (no matter deps)
    │
    ▼
MatterCore
    │
    ├─► MatterSystem
    │
    ├─► MatterRefinery ◄────────────────────┐
    │                                       │
    └─► MatterTransformation               │
            │                              │
            └─► MatterVisual ◄─────────────┤
                    │                      │
                    └─► MatterComposition ─┘
                            │
                            └─► MatterEvents
```

Editor modules depend on the corresponding runtime modules and form a
strict DAG with no cycles.

## Why one plugin

* One download + one `Plugins/Matter` folder → simpler for the main
  project to pin a commit of.
* Internal cross-module references stay as ordinary
  `PublicDependencyModuleNames`; no plugin-to-plugin wiring needed.
* All Matter gameplay tags, fragments, processors, and editor factories
  share a single versioned release.

## Development

Plugin-local builds (e.g. for unit tests or stand-alone inspection) can be
done from this directory once the project is fully cloned and the
`.uproject` is regenerated. The main project itself is built from the
top-level `ProjectTheForge` directory.
