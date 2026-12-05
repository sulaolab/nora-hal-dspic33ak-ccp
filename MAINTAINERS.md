# Maintenance and source provenance

The public HAL files are copied without transformation by the NORA HAL
publication pipeline. These Git blob identifiers make the published source set
auditable without naming or requiring access to a non-public repository.

| Public file | Git blob SHA-1 |
| --- | --- |
| `include/nora_ccp.h` | `a5483e01ae00146a5966453e334e7c4633a9f7e7` |
| `include/nora_ccp_input_capture.h` | `4f1f6eaaf0a483a9a3cbc5e1e0b3c6508a844ef9` |
| `include/nora_ccp_input_capture_conf_dspic33ak.h_example` | `c0e9166f2fc8c7bba2a641943d131cc53aab41b0` |
| `include/nora_ccp_input_capture_dspic33ak_fast.h` | `8fcb09cc26cdd158043b61a3c71b2974c4094420` |
| `include/nora_ccp_input_capture_dspic33ak_reg.h` | `cb812088ff7e478498da4fe5a3f85f8b90995113` |
| `src/nora_ccp_input_capture_dspic33ak.c` | `027dc6395caa7291f621ab0b3124d888cad64a40` |

Future source updates must retain byte identity with the selected canonical
files. Repository documentation, examples, tests, and CI are maintained here
because they describe the standalone package rather than product integration.
