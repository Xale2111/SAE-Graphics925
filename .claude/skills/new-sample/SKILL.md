---
name: new-sample
description: Create a new sample folder (C++ module + Slang shader) and register it in src/main.cc. Use when the student wants to start a new sample, e.g. "new sample hello_quad" or "start the course 2 sample".
---

# New sample

Scaffold a sample the student will then write. Follow AGENTS.md: explain what
you create, and leave the rendering work to the student unless they ask.

1. **Ask** (if not given): the id (lower case, digits, `_`; it becomes the
   folder name), the title, a one-line description and the course label
   (look at the existing `.course` values in `src/main.cc` and reuse one when
   it fits).
2. **Check** that `samples/<id>/` does not exist and the id is not already in
   `src/main.cc`.
3. **Create `samples/<id>/<id>.cppm`**, modelled on
   `samples/hello_triangle/hello_triangle.cppm`:
   - top-of-file summary comment, and a comment on the exported class,
   - imports grouped like hello_triangle's (`std`; `imgui`, `vulkan`;
     `core.*`; `romulan.*`), one blank line between groups,
   - `export module samples.<id>;`,
   - `export namespace samples { class <PascalCaseId> final : public romulan::Sample { ... }; }`
     with `Begin()`, `Draw(vk::CommandBuffer cmd)` and `OnGui()` declared,
   - `module :private;` then the implementation. Begin() creates the shader
     objects (same `CreateShader` helper as hello_triangle, copied into the
     anonymous namespace). Draw() is a `// TODO(student):` comment listing
     the steps (bind shaders, dynamic state, draw) and nothing more, unless
     the student asked for a working starting point.
4. **Create `samples/<id>/<id>.slang`** with a `VertexMain` and a
   `FragmentMain` entry point (a minimal pass-through: copy hello_triangle's
   structure, not its data).
5. **Register it in `src/main.cc`**: `import samples.<id>;` with the other
   imports, and a `registry.Add<samples::<PascalCaseId>>({...})` after the
   last one.
6. **Build and run** `cmake --build --preset debug`, then
   `cmake-build-debug/Debug/samples.exe --sample <id> --test --screenshot-dir screenshots`.
   It must build, exit 0 and log no `VUID-` message.
7. **Tell the student** which files you created, what the next step is (the
   TODO in Draw()) and which part of hello_triangle to reread.
