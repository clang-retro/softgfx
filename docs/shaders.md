# Shaders of Direct3D 8 and 9

softgfx runs the vertex shaders `vs_1_0` to `vs_3_0` and the pixel
shaders `ps_1_0` to `ps_3_0`. Direct3D 8 accepts shader model 1 only.
softgfx changes each shader into a program of
[softgl](https://github.com/clang-retro/softgl):

- A vertex shader of shader model 1 becomes an ARB vertex program
  (`!!ARBvp1.0`).
- A pixel shader of shader model 1 becomes an ARB fragment program
  (`!!ARBfp1.0`).
- A shader of shader model 2 or 3 becomes a GLSL 1.10 shader. Refer to
  "Shader models 2 and 3".

softgl reads the program text and runs it in its interpreter. The code
is in `src/d3d/shader.c` (shader model 1 and the program cache) and
`src/d3d/glsl.c` (shader models 2 and 3). Its interface is in
`src/d3d/d3dcore.h` ("Shaders"). Direct3D 8 and Direct3D 9 use it. In Direct3D 9, the
`dcl` instructions of a vertex shader connect the usages of the vertex
declaration to the input registers.

## How a shader goes to softgl

1. `d3dc_shader_create` reads the tokens of the function. It checks the
   version token, the opcodes and the number of parameters of each
   instruction. It makes the program text one time to find the errors.
   A shader with an error gives `D3DC_INVALIDCALL`.
2. Before a draw, the device sets the shaders and their constants with
   `d3dc_set_shaders`.
3. The draw makes a key (see "Program keys"). The shader keeps up to 8
   programs, one for each key. If the key has no program, the shader
   makes the program text and gives it to `glProgramStringARB`.
4. The device binds the programs, writes the constants to the
   environment parameters and turns on the program targets. After the
   draw, it turns them off.

The programs are shared objects of softgl. `d3dc_shader_free` deletes
them in the root context.

## Registers

### Vertex shaders

| Register | Program |
| --- | --- |
| `r0` to `r11` | `TEMP R0` to `R11` |
| `v0` to `v15` | `vertex.attrib[n]` (see "Input registers") |
| `c0` to `c95` | `PARAM c[96] = { program.env[0..95] }` |
| `c[a0.x + n]` | `c[A0.x + n]`. For n above 63, the array `cs` (from `program.env[32]`) |
| `a0.x` | `ADDRESS A0`. `mov a0.x` becomes `ARL`, which rounds down |
| `oPos` | A temporary. At the end, z changes from 0 to w (Direct3D) to -w to w (GL) |
| `oD0`, `oD1` | `result.color`, `result.color.secondary` |
| `oT0` to `oT7` | `result.texcoord[n]` |
| `oFog` | `result.fogcoord.x` |
| `oPts` | `result.pointsize.x`. The device turns on `GL_VERTEX_PROGRAM_POINT_SIZE_ARB` |

### Pixel shaders

| Register | Program |
| --- | --- |
| `r0` to `r5` | `TEMP R0` to `R5`. `R0` is the color at the end |
| `t0` to `t3` (`ps_1_1` to `ps_1_3`) | `TEMP T0` to `T3` |
| `t0` to `t5` (`ps_1_4`) | `fragment.texcoord[n]` |
| `v0`, `v1` | `fragment.color.primary`, `fragment.color.secondary` |
| `c0` to `c7` | `PARAM c[8] = { program.env[0..7] }` |
| The bump matrix of stage n | `program.env[8 + n]`: (M00, M01, M10, M11) |
| The luminance of stage n | `program.env[16 + n]`: (scale, offset, 0, 0) |

A `def` instruction becomes a `PARAM` with the four values. The
instructions use this parameter in place of the constant.

### Input registers

softgl keeps fewer than 4 values for some generic attributes: the
normal (2), the secondary color (4) and the fog coordinate (5). It
clamps the color (3). Thus softgfx does not send the input registers
to the attributes of the same number. It gives each input register
that the shader reads one of the attributes 0, 1, 6, 7 and 8 to 15, in
the order of the registers. These attributes keep 4 floats. Attribute
0 goes last for each vertex, because it makes the vertex.
`d3dc_shader_input` gives the attribute of a register.

A shader can read 12 input registers at most.

## Instructions

### Vertex shaders

| Instructions | Program |
| --- | --- |
| `mov`, `add`, `sub`, `mad`, `mul`, `dp3`, `dp4`, `min`, `max`, `slt`, `sge`, `lit`, `dst`, `frc` | The instruction of the same name |
| `rcp`, `rsq` | `RCP`, `RSQ` on the component of the last place of the swizzle |
| `exp`, `log` | `EX2`, `LG2` (of the absolute value) |
| `expp`, `logp` | `EXP`, `LOG` |
| `m4x4`, `m4x3`, `m3x4`, `m3x3`, `m3x2` | One `DP4` or `DP3` for each row |
| `def`, `dcl` (Direct3D 9) | A `PARAM`; nothing |

### Pixel shaders

The arithmetic instructions (`mov`, `add`, `sub`, `mul`, `mad`, `lrp`,
`dp3`, `dp4`, `cnd`, `cmp`, `bem`) write their destination directly,
with `_SAT` for the saturate modifier. These cases use a temporary:

- A shift (`_x2`, `_x4`, `_x8`, `_d2`, `_d4`, `_d8`). A shift that makes
  the value larger keeps the value in the range -8 to 8.
- A co-issued pair. The two parts read their sources first, then the
  program writes the two results.

The source modifiers `_bias`, `_bx2`, `1-x` and `_x2` (`ps_1_4`) use a
scratch register. Negation and the swizzle are parts of the operand.

| Instruction | Program |
| --- | --- |
| `cnd d, s0, s1, s2` | `d = s0 > 0.5 ? s1 : s2` with `SUB` and `CMP`. `ps_1_1` to `ps_1_3` use the alpha of `s0` |
| `cmp d, s0, s1, s2` | `CMP` with `s1` and `s2` changed |
| `tex` | `TEX`, or `TXP` when `D3DTTFF_PROJECTED` is set |
| `texcoord` | The coordinates, from 0 to 1, with w = 1 |
| `texkill` | `KIL` on x, y and z |
| `texbem`, `texbeml` | The bump matrix changes the coordinates, then `TEX`. `texbeml` multiplies by the luminance (0 to 1) |
| `texreg2ar`, `texreg2gb`, `texreg2rgb` | `TEX` at (a, r), (g, b) or (r, g, b) of the source |
| `texm3x2pad`, `texm3x2tex`, `texm3x2depth` | Dot products to a temporary, then `TEX` or `result.depth` = z / w |
| `texm3x3pad`, `texm3x3tex`, `texm3x3`, `texm3x3spec`, `texm3x3vspec` | Dot products to a temporary, then `TEX`, the vector, or `TEX` at the reflection of the eye vector |
| `texdp3`, `texdp3tex` | `DP3`, then `TEX` for `texdp3tex` |
| `texld`, `texcrd` (`ps_1_4`) | `TEX` or `MOV`. `_dz` and `_dw` divide x and y by z or w |
| `texdepth` (`ps_1_4`) | `result.depth` = r5.r / r5.g |
| `phase` | Nothing |

## Shader models 2 and 3

The ARB programs have no flow control, so the shaders of shader models
2 and 3 become GLSL shaders. softgl uses each stage separately: a
stage with a GLSL shader uses it, a stage with an ARB program uses the
program, and a stage with neither uses the fixed function pipeline. Thus
a `vs_2_0` shader can draw with the fixed function pixel pipeline or
with a `ps_1_4` shader.

1. `d3dc_shader_create` checks the tokens (with the instruction lengths
   of shader model 2) and makes the GLSL text one time to find the
   errors.
2. Before a draw, the device links the vertex shader and the pixel
   shader into one GLSL program (`d3dc_glsl_program`). A cache keeps the
   last 32 programs, with the shaders and the keys of the two stages.
3. The device sets the uniforms and calls `glUseProgram`. After the
   draw, it calls `glUseProgram(0)`.

Registers and uniforms:

| Direct3D | GLSL |
| --- | --- |
| `c#`, `i#`, `b#` of a vertex shader | `uniform vec4 vc[]`, `ivec4 vi[16]`, `bool vb[16]` |
| `c#`, `i#`, `b#` of a pixel shader | `pc[]`, `pi[16]`, `pb[16]` |
| `def`, `defi`, `defb` | `const` values `k#`, `ki#`, `kb#` |
| `r#`, `a0`, `aL`, `p0` | Globals `r#` (`vec4`), `a0` (`ivec4`), `aL` (`int`), `p0` (`bvec4`) |
| `v#` of a vertex shader | `attribute vec4 v#`, at the slot of its usage |
| `s#` | `uniform sampler2D`, `samplerCube` or `sampler3D` `s#`, on texture unit # |
| `vPos`, `vFace` | `gl_FragCoord` (with the render target height `d3d_rth`), `gl_FrontFacing` |
| `oC0`, `oDepth` | `gl_FragColor`, `gl_FragDepth` |
| `oC0` to `oC3` (multiple render targets) | `gl_FragData[0]` to `gl_FragData[3]` |

softgl has 8 texture units. When a pixel shader reads only the samplers
0 to 7, sampler n uses unit n. When it reads one of the samplers 8 to
15, the samplers that it reads get the units 0, 1, 2 and on, in the
order of their numbers (`d3dc_shader_unit`). For that draw, the device
gives each unit the texture and the sampler states of its sampler
(`d3dc_set_unit_texture`). A pixel shader that reads more than 8
samplers gives `D3DERR_INVALIDCALL`.

The vertex shader and the pixel shader connect through the semantics
of the `dcl` instructions:

| Usage | GLSL varying |
| --- | --- |
| `TEXCOORD0` to `TEXCOORD7` | `gl_TexCoord[n]` |
| `COLOR0`, `COLOR1` | `gl_FrontColor`, `gl_FrontSecondaryColor` (`gl_Color`, `gl_SecondaryColor` in the pixel shader) |
| `FOG` | `gl_FogFragCoord` |
| Other | `varying vec4 d3d_u<usage>_<index>` |

The flow control:

- `rep` and `loop` become `for` loops. `loop` keeps `aL` and sets it
  back at `endloop`. `break`, `breakc` and `breakp` become `break`.
- `if`, `ifc`, `else` and `endif` become `if` and `else`.
- A `label` becomes a function. `call` and `callnz` call it. `ret` in
  a function becomes `return`.
- An instruction with a predicate writes only the components where
  `p0` is true.

The position of Direct3D has z from 0 to w. The vertex shader writes
`gl_Position.z = 2z - w` for GL. A `ps_2_0` or `ps_2_x` shader applies
the fog of the device in the shader. A `ps_3_0` shader does its own
fog, as in Direct3D.

## Program keys

The text of a program changes with these states, so the key of a
program has them:

| Bits | State |
| --- | --- |
| 3n, 3n + 1 | The texture target of stage n: 2D, cube or volume (`D3DC_SH_2D`, `D3DC_SH_CUBE`, `D3DC_SH_3D`) |
| 3n + 2 | `D3DC_SH_PROJ`: stage n divides its coordinates by the last one |
| 24, 25 | The fog of a pixel shader: 0 none, 1 linear, 2 exp, 3 exp2 (`OPTION ARB_fog_*`) |
| 26 | `D3DC_SH_FOGW`: the vertex shader gives w as the fog distance |

## Fog

- With a vertex shader and vertex fog, `oFog` is the fog factor. The
  device uses linear fog from 1 to 0 on the fog coordinate.
- With a vertex shader and table fog, the program writes w of `oPos`
  to the fog coordinate. The fog distance is then w.
- A pixel shader gets an `OPTION ARB_fog_*` line for the fog mode of the
  device. softgl applies the fog after the program.

## Performance

A program runs in the interpreter of softgl. The fragment programs use
the floating point rasterizer. Measured with `examples/d3d8cube` under
Xvfb, 400 frames of 320 x 240:

| Mode | Time |
| --- | --- |
| Fixed function | 1.14 s |
| `vs_1_1` and `ps_1_4` | 1.61 s |

Measured with `examples/d3d9cube` on the memory back end, 300 frames of
320 x 240:

| Mode | Time |
| --- | --- |
| Fixed function | 0.91 s |
| `vs_1_1` and `ps_1_4` (light for each vertex) | 1.23 s |
| `vs_3_0` and `ps_3_0` (light for each pixel) | 3.12 s |

The `ps_3_0` shader has more instructions for each pixel (`nrm`, `dp3`,
`add`). Callgrind gives 63% of the time to the interpreter of softgl
(`run_from`). The GLSL text of the translator has no extra
instructions.

Before the pixel shader instructions wrote their destinations directly,
the shader mode took 2.50 s. Callgrind gives half of the time to the
interpreter of softgl (`run_from`). Fewer instructions in a program
give a faster draw.

## Limits

- A vertex shader reads at most 12 input registers.
- With a vertex shader and no pixel shader, texture stage n uses the
  texture coordinates `oTn`. `D3DTSS_TEXCOORDINDEX` is not used.
- The user clip planes do not operate with a vertex shader.
- The registers of a pixel shader are not clamped to the range -8 to 8,
  but after a shift. The constants are not clamped to -1 to 1.
- At the start of phase 2 of `ps_1_4`, the alpha of the registers stays.
- `texm3x3diff` is not supported. The patches and the tessellator are
  not supported.
- Shader models 2 and 3: a pixel shader can read at most 8 different
  samplers. `texldd` does not use its gradients. A vertex shader cannot read a
  texture. The relative addressing of the input and output registers
  (`v[aL]`, `o[aL]`) is not supported.
