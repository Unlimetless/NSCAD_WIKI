vals = [
    "0x1.a4c912576cb47p-28",
    "0x1p-26",
    "0x1p-27",
    "0x1.6a09e667f3bcdp-26",
    "0x1.e847ep+19",
    "0x1.e848p+19",
    "0x1.312cfep+23",
    "0x1.312dp+23",
    "0x1.7d784p+26",
    "0x1.7d783fffffffep+26",
    "0x1p-36",
    "0x1.ffffffffffffep-1",
    "0x1.ffffffffffffcp-1",
]
for text in vals:
    value = float.fromhex(text)
    print(f"{text} {value:.18e}")
print("lost_1e6", float.fromhex("0x1.e848p+19") - 1.0)
print("far_dy", float.fromhex("0x1.7d784p+26") - float.fromhex("0x1.7d783fffffffep+26"))
