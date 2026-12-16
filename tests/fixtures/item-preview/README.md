Item preview regression fixture
===============================
The `iron_bloom` and `wrought_iron_ingot` JSON/PNG pairs are verbatim Magneticraft2 assets at
5e5cb3440daa8bd642574c5f473bc5028fecfcb0. No substitute ingot geometry.
The `minecraft:item/generated` parent here is a minimal TEST resource pointing
to the built-in generator; it tests `none` context and is not distributed as a
runtime/game texture pack. Production previews resolve the user's actual client
JAR, including its inherited fixed/ground transforms.
