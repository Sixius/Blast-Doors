40d0a0: push   ebp
40d0a1: mov    ebp, esp
40d0a3: push   ebx
40d0a4: push   esi
40d0a5: push   edi
40d0a6: push   eax
40d0a7: mov    eax, dword ptr [ebp + 8]
40d0aa: cmp    dword ptr [eax + 9], 0
40d0ae: jne    0x40d0f5
40d0b0: cmp    word ptr [eax + 0xf], 0x18
40d0b5: jl     0x40d0f5
40d0b7: push   esi
40d0b8: push   edi
40d0b9: push   ebp
40d0ba: push   edx
40d0bb: push   ecx
40d0bc: push   ebx
40d0bd: push   eax
40d0be: mov    esi, dword ptr [0x4421f4]    ; g_pTerrainBits
40d0c4: mov    edi, dword ptr [0x4421f0]    ; g_pDepthBits
40d0ca: mov    ebp, 0x4881d0
40d0cf: movsx  ebx, byte ptr [eax + 5]
40d0d3: movsx  ecx, word ptr [eax + 0xf]
40d0d7: neg    ebx
40d0d9: add    ebx, ecx
40d0db: movsx  ecx, word ptr [eax + 0xd]
40d0df: add    ebp, ecx
40d0e1: add    ebp, ecx
40d0e3: movsx  edx, byte ptr [eax + 2]
40d0e7: call   dword ptr [edx*4 + 0x42d678]
40d0ee: pop    eax
40d0ef: pop    ebx
40d0f0: pop    ecx
40d0f1: pop    edx
40d0f2: pop    ebp
40d0f3: pop    edi
40d0f4: pop    esi
40d0f5: pop    eax
40d0f6: pop    edi
40d0f7: pop    esi
40d0f8: pop    ebx
40d0f9: pop    ebp
40d0fa: ret    
40d0fb: nop    
40d0fc: nop    
40d0fd: nop    
40d0fe: nop    
40d0ff: nop    
40d100: sub    ebx, 4
40d103: cmp    ebx, 0x18
40d106: jge    0x40d10d
40d108: mov    ebx, 0x18
40d10d: mov    dh, byte ptr [eax]
40d10f: mov    dl, byte ptr [eax + 3]
40d112: mov    eax, 0x1df
40d117: sub    eax, ebx
40d119: imul   eax, eax, 0x20c
40d11f: add    eax, ecx
40d121: movsx  ecx, word ptr [ebp]
40d125: cmp    cx, bx
40d128: jle    0x40d138
40d12a: mov    word ptr [ebp], bx
40d12e: sub    cx, bx
40d131: push   eax
40d132: call   0x40e3a0
40d137: pop    eax
40d138: add    ebp, 2
40d13b: add    eax, 1
40d13e: movsx  ecx, word ptr [ebp]
40d142: cmp    cx, bx
40d145: jle    0x40d155
40d147: mov    word ptr [ebp], bx
40d14b: sub    cx, bx
40d14e: push   eax
40d14f: call   0x40e3a0
40d154: pop    eax
40d155: add    ebp, 2
40d158: sub    ebx, 1
40d15b: add    eax, 0x20d
40d160: movsx  ecx, word ptr [ebp]
40d164: cmp    cx, bx
40d167: jle    0x40d177
40d169: mov    word ptr [ebp], bx
40d16d: sub    cx, bx
40d170: push   eax
40d171: call   0x40e3a0
40d176: pop    eax
40d177: add    ebp, 2
40d17a: add    eax, 1
40d17d: movsx  ecx, word ptr [ebp]
40d181: cmp    cx, bx
40d184: jle    0x40d194
40d186: mov    word ptr [ebp], bx
40d18a: sub    cx, bx
40d18d: push   eax
40d18e: call   0x40e3a0
40d193: pop    eax
40d194: add    ebp, 2
40d197: add    ebx, 1
40d19a: sub    eax, 0x20b
40d19f: movsx  ecx, word ptr [ebp]
40d1a3: cmp    cx, bx
40d1a6: jle    0x40d1b6
40d1a8: mov    word ptr [ebp], bx
40d1ac: sub    cx, bx
40d1af: push   eax
40d1b0: call   0x40e3a0
40d1b5: pop    eax
40d1b6: add    ebp, 2
40d1b9: add    eax, 1
40d1bc: movsx  ecx, word ptr [ebp]
40d1c0: cmp    cx, bx
40d1c3: jle    0x40d1d3
40d1c5: mov    word ptr [ebp], bx
40d1c9: sub    cx, bx
40d1cc: push   eax
40d1cd: call   0x40e3a0
40d1d2: pop    eax
40d1d3: ret    
40d1d4: nop    
40d1d5: nop    
40d1d6: nop    
40d1d7: nop    
40d1d8: nop    
40d1d9: nop    
40d1da: nop    
40d1db: nop    
40d1dc: nop    
40d1dd: nop    
40d1de: nop    
40d1df: nop    
40d1e0: mov    ebx, 0x18
40d1e5: mov    dh, byte ptr [eax]
40d1e7: mov    dl, byte ptr [eax + 3]
40d1ea: mov    eax, 0x1df
40d1ef: sub    eax, ebx
40d1f1: imul   eax, eax, 0x20c
40d1f7: add    eax, ecx
40d1f9: movsx  ecx, word ptr [ebp]
40d1fd: cmp    cx, bx
40d200: jle    0x40d210
40d202: mov    word ptr [ebp], bx
40d206: sub    cx, bx
40d209: push   eax
40d20a: call   0x40e3a0
40d20f: pop    eax
40d210: add    ebp, 2
40d213: add    eax, 1
40d216: movsx  ecx, word ptr [ebp]
40d21a: cmp    cx, bx
40d21d: jle    0x40d22d
40d21f: mov    word ptr [ebp], bx
40d223: sub    cx, bx
40d226: push   eax
40d227: call   0x40e3a0
40d22c: pop    eax
40d22d: add    ebp, 2
40d230: sub    ebx, 1
40d233: add    eax, 0x20d
40d238: movsx  ecx, word ptr [ebp]
40d23c: cmp    cx, bx
40d23f: jle    0x40d24f
40d241: mov    word ptr [ebp], bx
40d245: sub    cx, bx
40d248: push   eax
40d249: call   0x40e3a0
40d24e: pop    eax
40d24f: add    ebp, 2
40d252: add    eax, 1
40d255: movsx  ecx, word ptr [ebp]
40d259: cmp    cx, bx
40d25c: jle    0x40d26c
40d25e: mov    word ptr [ebp], bx
40d262: sub    cx, bx
40d265: push   eax
40d266: call   0x40e3a0
40d26b: pop    eax
40d26c: add    ebp, 2
40d26f: add    ebx, 1
40d272: sub    eax, 0x20b
40d277: movsx  ecx, word ptr [ebp]
40d27b: cmp    cx, bx
40d27e: jle    0x40d28e
40d280: mov    word ptr [ebp], bx
40d284: sub    cx, bx
40d287: push   eax
40d288: call   0x40e3a0
40d28d: pop    eax
40d28e: add    ebp, 2
40d291: add    eax, 1
40d294: movsx  ecx, word ptr [ebp]
40d298: cmp    cx, bx
40d29b: jle    0x40d2ab
40d29d: mov    word ptr [ebp], bx
40d2a1: sub    cx, bx
40d2a4: push   eax
40d2a5: call   0x40e3a0
40d2aa: pop    eax
40d2ab: ret    
40d2ac: nop    
40d2ad: nop    
40d2ae: nop    
40d2af: nop    
40d2b0: sub    ebx, 4
40d2b3: cmp    ebx, 0x18
40d2b6: jge    0x40d2bd
40d2b8: mov    ebx, 0x18
40d2bd: mov    dh, byte ptr [eax]
40d2bf: mov    dl, byte ptr [eax + 3]
40d2c2: mov    eax, 0x1df
40d2c7: sub    eax, ebx
40d2c9: imul   eax, eax, 0x20c
40d2cf: add    eax, ecx
40d2d1: movsx  ecx, word ptr [ebp]
40d2d5: cmp    cx, bx
40d2d8: jle    0x40d2e8
40d2da: mov    word ptr [ebp], bx
40d2de: sub    cx, bx
40d2e1: push   eax
40d2e2: call   0x40e3a0
40d2e7: pop    eax
40d2e8: add    ebp, 2
40d2eb: add    eax, 1
40d2ee: movsx  ecx, word ptr [ebp]
40d2f2: cmp    cx, bx
40d2f5: jle    0x40d305
40d2f7: mov    word ptr [ebp], bx
40d2fb: sub    cx, bx
40d2fe: push   eax
40d2ff: call   0x40e3a0
40d304: pop    eax
40d305: add    ebp, 2
40d308: sub    ebx, 1
40d30b: add    eax, 0x20d
40d310: movsx  ecx, word ptr [ebp]
40d314: cmp    cx, bx
40d317: jle    0x40d336
40d319: mov    word ptr [ebp], bx
40d31d: sub    cx, bx
40d320: push   eax
40d321: mov    byte ptr [esi + eax], 0x20
40d325: mov    byte ptr [edi + eax], dl
40d328: dec    ecx
40d329: je     0x40d335
40d32b: sub    eax, 0x20c
40d330: call   0x40e3a0
40d335: pop    eax
40d336: add    ebp, 2
40d339: add    eax, 1
40d33c: movsx  ecx, word ptr [ebp]
40d340: cmp    cx, bx
40d343: jle    0x40d362
40d345: mov    word ptr [ebp], bx
40d349: sub    cx, bx
40d34c: push   eax
40d34d: mov    byte ptr [esi + eax], 0x20
40d351: mov    byte ptr [edi + eax], dl
40d354: dec    ecx
40d355: je     0x40d361
40d357: sub    eax, 0x20c
40d35c: call   0x40e3a0
40d361: pop    eax
40d362: add    ebp, 2
40d365: add    ebx, 1
40d368: sub    eax, 0x20b
40d36d: movsx  ecx, word ptr [ebp]
40d371: cmp    cx, bx
40d374: jle    0x40d384
40d376: mov    word ptr [ebp], bx
40d37a: sub    cx, bx
40d37d: push   eax
40d37e: call   0x40e3a0
40d383: pop    eax
40d384: add    ebp, 2
40d387: add    eax, 1
40d38a: movsx  ecx, word ptr [ebp]
40d38e: cmp    cx, bx
40d391: jle    0x40d3a1
40d393: mov    word ptr [ebp], bx
40d397: sub    cx, bx
40d39a: push   eax
40d39b: call   0x40e3a0
40d3a0: pop    eax
40d3a1: ret    
40d3a2: nop    
40d3a3: nop    
40d3a4: nop    
40d3a5: nop    
40d3a6: nop    
40d3a7: nop    
40d3a8: nop    
40d3a9: nop    
40d3aa: nop    
40d3ab: nop    
40d3ac: nop    
40d3ad: nop    
40d3ae: nop    
40d3af: nop    
40d3b0: cmp    ebx, 0x18
40d3b3: jge    0x40d3bb
40d3b5: call   0x40d1e0
40d3ba: ret    
40d3bb: sub    ebx, 4
40d3be: mov    dh, byte ptr [eax]
40d3c0: mov    dl, byte ptr [eax + 3]
40d3c3: mov    eax, 0x1df
40d3c8: sub    eax, ebx
40d3ca: imul   eax, eax, 0x20c
40d3d0: add    eax, ecx
40d3d2: push   dx
40d3d4: and    dh, 0x1f
40d3d7: shr    dh, 1
40d3d9: or     dh, 0x60
40d3dc: ror    edx, 0x10
40d3df: pop    dx
40d3e1: movsx  ecx, word ptr [ebp]
40d3e5: cmp    cx, bx
40d3e8: jle    0x40d43c
40d3ea: mov    word ptr [ebp], bx
40d3ee: sub    cx, bx
40d3f1: push   eax
40d3f2: push   edx
40d3f3: mov    byte ptr [esi + eax], dh
40d3f6: mov    byte ptr [edi + eax], dl
40d3f9: dec    cx
40d3fb: je     0x40d43a
40d3fd: sub    eax, 0x20c
40d402: mov    byte ptr [esi + eax], dh
40d405: mov    byte ptr [edi + eax], dl
40d408: dec    cx
40d40a: je     0x40d43a
40d40c: ror    edx, 0x10
40d40f: sub    eax, 0x20c
40d414: mov    byte ptr [esi + eax], dh
40d417: mov    byte ptr [edi + eax], dl
40d41a: dec    cx
40d41c: je     0x40d43a
40d41e: sub    eax, 0x20c
40d423: mov    byte ptr [esi + eax], dh
40d426: mov    byte ptr [edi + eax], dl
40d429: dec    cx
40d42b: je     0x40d43a
40d42d: ror    edx, 0x10
40d430: sub    eax, 0x20c
40d435: call   0x40e3a0
40d43a: pop    edx
40d43b: pop    eax
40d43c: add    ebp, 2
40d43f: add    eax, 1
40d442: movsx  ecx, word ptr [ebp]
40d446: cmp    cx, bx
40d449: jle    0x40d47f
40d44b: mov    word ptr [ebp], bx
40d44f: sub    cx, bx
40d452: push   eax
40d453: push   edx
40d454: ror    edx, 0x10
40d457: mov    byte ptr [esi + eax], dh
40d45a: mov    byte ptr [edi + eax], dl
40d45d: dec    cx
40d45f: je     0x40d47d
40d461: sub    eax, 0x20c
40d466: mov    byte ptr [esi + eax], dh
40d469: mov    byte ptr [edi + eax], dl
40d46c: dec    cx
40d46e: je     0x40d47d
40d470: ror    edx, 0x10
40d473: sub    eax, 0x20c
40d478: call   0x40e3a0
40d47d: pop    edx
40d47e: pop    eax
40d47f: add    ebp, 2
40d482: sub    ebx, 1
40d485: add    eax, 0x20d
40d48a: movsx  ecx, word ptr [ebp]
40d48e: cmp    cx, bx
40d491: jle    0x40d4f4
40d493: mov    word ptr [ebp], bx
40d497: sub    cx, bx
40d49a: push   eax
40d49b: push   edx
40d49c: mov    byte ptr [esi + eax], dh
40d49f: mov    byte ptr [edi + eax], dl
40d4a2: dec    cx
40d4a4: je     0x40d4f2
40d4a6: sub    eax, 0x20c
40d4ab: mov    byte ptr [esi + eax], dh
40d4ae: mov    byte ptr [edi + eax], dl
40d4b1: dec    cx
40d4b3: je     0x40d4f2
40d4b5: sub    eax, 0x20c
40d4ba: mov    byte ptr [esi + eax], dh
40d4bd: mov    byte ptr [edi + eax], dl
40d4c0: dec    cx
40d4c2: je     0x40d4f2
40d4c4: ror    edx, 0x10
40d4c7: sub    eax, 0x20c
40d4cc: mov    byte ptr [esi + eax], dh
40d4cf: mov    byte ptr [edi + eax], dl
40d4d2: dec    cx
40d4d4: je     0x40d4f2
40d4d6: sub    eax, 0x20c
40d4db: mov    byte ptr [esi + eax], dh
40d4de: mov    byte ptr [edi + eax], dl
40d4e1: dec    cx
40d4e3: je     0x40d4f2
40d4e5: ror    edx, 0x10
40d4e8: sub    eax, 0x20c
40d4ed: call   0x40e3a0
40d4f2: pop    edx
40d4f3: pop    eax
40d4f4: add    ebp, 2
40d4f7: add    eax, 1
40d4fa: movsx  ecx, word ptr [ebp]
40d4fe: cmp    cx, bx
40d501: jle    0x40d546
40d503: mov    word ptr [ebp], bx
40d507: sub    cx, bx
40d50a: push   eax
40d50b: push   edx
40d50c: mov    byte ptr [esi + eax], dh
40d50f: mov    byte ptr [edi + eax], dl
40d512: dec    cx
40d514: je     0x40d544
40d516: ror    edx, 0x10
40d519: sub    eax, 0x20c
40d51e: mov    byte ptr [esi + eax], dh
40d521: mov    byte ptr [edi + eax], dl
40d524: dec    cx
40d526: je     0x40d544
40d528: sub    eax, 0x20c
40d52d: mov    byte ptr [esi + eax], dh
40d530: mov    byte ptr [edi + eax], dl
40d533: dec    cx
40d535: je     0x40d544
40d537: ror    edx, 0x10
40d53a: sub    eax, 0x20c
40d53f: call   0x40e3a0
40d544: pop    edx
40d545: pop    eax
40d546: add    ebp, 2
40d549: add    ebx, 1
40d54c: sub    eax, 0x20b
40d551: movsx  ecx, word ptr [ebp]
40d555: cmp    cx, bx
40d558: jle    0x40d5ac
40d55a: mov    word ptr [ebp], bx
40d55e: sub    cx, bx
40d561: push   eax
40d562: push   edx
40d563: mov    byte ptr [esi + eax], dh
40d566: mov    byte ptr [edi + eax], dl
40d569: dec    cx
40d56b: je     0x40d5aa
40d56d: sub    eax, 0x20c
40d572: mov    byte ptr [esi + eax], dh
40d575: mov    byte ptr [edi + eax], dl
40d578: dec    cx
40d57a: je     0x40d5aa
40d57c: ror    edx, 0x10
40d57f: sub    eax, 0x20c
40d584: mov    byte ptr [esi + eax], dh
40d587: mov    byte ptr [edi + eax], dl
40d58a: dec    cx
40d58c: je     0x40d5aa
40d58e: sub    eax, 0x20c
40d593: mov    byte ptr [esi + eax], dh
40d596: mov    byte ptr [edi + eax], dl
40d599: dec    cx
40d59b: je     0x40d5aa
40d59d: ror    edx, 0x10
40d5a0: sub    eax, 0x20c
40d5a5: call   0x40e3a0
40d5aa: pop    edx
40d5ab: pop    eax
40d5ac: add    ebp, 2
40d5af: add    eax, 1
40d5b2: movsx  ecx, word ptr [ebp]
40d5b6: cmp    cx, bx
40d5b9: jle    0x40d5ef
40d5bb: mov    word ptr [ebp], bx
40d5bf: sub    cx, bx
40d5c2: push   eax
40d5c3: push   edx
40d5c4: ror    edx, 0x10
40d5c7: mov    byte ptr [esi + eax], dh
40d5ca: mov    byte ptr [edi + eax], dl
40d5cd: dec    cx
40d5cf: je     0x40d5ed
40d5d1: sub    eax, 0x20c
40d5d6: mov    byte ptr [esi + eax], dh
40d5d9: mov    byte ptr [edi + eax], dl
40d5dc: dec    cx
40d5de: je     0x40d5ed
40d5e0: ror    edx, 0x10
40d5e3: sub    eax, 0x20c
40d5e8: call   0x40e3a0
40d5ed: pop    edx
40d5ee: pop    eax
40d5ef: ret    
40d5f0: cmp    ebx, 0x18
40d5f3: jge    0x40d5fb
40d5f5: call   0x40d1e0
40d5fa: ret    
40d5fb: movsx  dx, byte ptr [eax + 4]
40d600: add    edx, dword ptr [0x489254]    ; g_nFrame
40d606: and    dl, 7
40d609: add    dl, 0x14
40d60c: mov    byte ptr [0x4421f8], dl
40d612: mov    dh, byte ptr [eax]
40d614: mov    dl, byte ptr [eax + 3]
40d617: movsx  eax, byte ptr [eax + 8]
40d61b: neg    eax
40d61d: add    eax, ebx
40d61f: cmp    eax, 0x18
40d622: jg     0x40d629
40d624: mov    eax, 0x18
40d629: mov    word ptr [0x4421fc], ax
40d62f: neg    eax
40d631: add    eax, 0x1df
40d636: imul   eax, eax, 0x20c
40d63c: add    eax, ecx
40d63e: mov    dword ptr [0x442200], eax
40d643: mov    eax, 0x1df
40d648: sub    eax, ebx
40d64a: imul   eax, eax, 0x20c
40d650: add    eax, ecx
40d652: movsx  ecx, word ptr [ebp]
40d656: cmp    cx, bx
40d659: jle    0x40d66b
40d65b: mov    word ptr [ebp], bx
40d65f: sub    cx, bx
40d662: push   eax
40d663: call   0x40e3a0
40d668: pop    eax
40d669: mov    ecx, ebx
40d66b: cmp    cx, word ptr [0x4421fc]
40d672: jle    0x40d6a8
40d674: xchg   dword ptr [0x442200], eax
40d67a: xchg   word ptr [0x4421fc], bx
40d681: xchg   byte ptr [0x4421f8], dh
40d687: mov    word ptr [ebp], bx
40d68b: sub    cx, bx
40d68e: push   eax
40d68f: call   0x40e3a0
40d694: pop    eax
40d695: xchg   dword ptr [0x442200], eax
40d69b: xchg   word ptr [0x4421fc], bx
40d6a2: xchg   byte ptr [0x4421f8], dh
40d6a8: add    ebp, 2
40d6ab: add    eax, 1
40d6ae: add    dword ptr [0x442200], 1
40d6b5: movsx  ecx, word ptr [ebp]
40d6b9: cmp    cx, bx
40d6bc: jle    0x40d6ce
40d6be: mov    word ptr [ebp], bx
40d6c2: sub    cx, bx
40d6c5: push   eax
40d6c6: call   0x40e3a0
40d6cb: pop    eax
40d6cc: mov    ecx, ebx
40d6ce: cmp    cx, word ptr [0x4421fc]
40d6d5: jle    0x40d70b
40d6d7: xchg   dword ptr [0x442200], eax
40d6dd: xchg   word ptr [0x4421fc], bx
40d6e4: xchg   byte ptr [0x4421f8], dh
40d6ea: mov    word ptr [ebp], bx
40d6ee: sub    cx, bx
40d6f1: push   eax
40d6f2: call   0x40e3a0
40d6f7: pop    eax
40d6f8: xchg   dword ptr [0x442200], eax
40d6fe: xchg   word ptr [0x4421fc], bx
40d705: xchg   byte ptr [0x4421f8], dh
40d70b: add    ebp, 2
40d70e: add    eax, 1
40d711: add    dword ptr [0x442200], 0x20d
40d71b: sub    word ptr [0x4421fc], 1
40d723: movsx  ecx, word ptr [ebp]
40d727: cmp    cx, bx
40d72a: jle    0x40d73c
40d72c: mov    word ptr [ebp], bx
40d730: sub    cx, bx
40d733: push   eax
40d734: call   0x40e3a0
40d739: pop    eax
40d73a: mov    ecx, ebx
40d73c: cmp    cx, word ptr [0x4421fc]
40d743: jle    0x40d779
40d745: xchg   dword ptr [0x442200], eax
40d74b: xchg   word ptr [0x4421fc], bx
40d752: xchg   byte ptr [0x4421f8], dh
40d758: mov    word ptr [ebp], bx
40d75c: sub    cx, bx
40d75f: push   eax
40d760: call   0x40e3a0
40d765: pop    eax
40d766: xchg   dword ptr [0x442200], eax
40d76c: xchg   word ptr [0x4421fc], bx
40d773: xchg   byte ptr [0x4421f8], dh
40d779: add    ebp, 2
40d77c: add    eax, 1
40d77f: add    dword ptr [0x442200], 1
40d786: movsx  ecx, word ptr [ebp]
40d78a: cmp    cx, bx
40d78d: jle    0x40d79f
40d78f: mov    word ptr [ebp], bx
40d793: sub    cx, bx
40d796: push   eax
40d797: call   0x40e3a0
40d79c: pop    eax
40d79d: mov    ecx, ebx
40d79f: cmp    cx, word ptr [0x4421fc]
40d7a6: jle    0x40d7dc
40d7a8: xchg   dword ptr [0x442200], eax
40d7ae: xchg   word ptr [0x4421fc], bx
40d7b5: xchg   byte ptr [0x4421f8], dh
40d7bb: mov    word ptr [ebp], bx
40d7bf: sub    cx, bx
40d7c2: push   eax
40d7c3: call   0x40e3a0
40d7c8: pop    eax
40d7c9: xchg   dword ptr [0x442200], eax
40d7cf: xchg   word ptr [0x4421fc], bx
40d7d6: xchg   byte ptr [0x4421f8], dh
40d7dc: add    ebp, 2
40d7df: add    eax, 1
40d7e2: add    word ptr [0x4421fc], 1
40d7ea: sub    dword ptr [0x442200], 0x20b
40d7f4: movsx  ecx, word ptr [ebp]
40d7f8: cmp    cx, bx
40d7fb: jle    0x40d80d
40d7fd: mov    word ptr [ebp], bx
40d801: sub    cx, bx
40d804: push   eax
40d805: call   0x40e3a0
40d80a: pop    eax
40d80b: mov    ecx, ebx
40d80d: cmp    cx, word ptr [0x4421fc]
40d814: jle    0x40d84a
40d816: xchg   dword ptr [0x442200], eax
40d81c: xchg   word ptr [0x4421fc], bx
40d823: xchg   byte ptr [0x4421f8], dh
40d829: mov    word ptr [ebp], bx
40d82d: sub    cx, bx
40d830: push   eax
40d831: call   0x40e3a0
40d836: pop    eax
40d837: xchg   dword ptr [0x442200], eax
40d83d: xchg   word ptr [0x4421fc], bx
40d844: xchg   byte ptr [0x4421f8], dh
40d84a: add    ebp, 2
40d84d: add    eax, 1
40d850: add    dword ptr [0x442200], 1
40d857: movsx  ecx, word ptr [ebp]
40d85b: cmp    cx, bx
40d85e: jle    0x40d870
40d860: mov    word ptr [ebp], bx
40d864: sub    cx, bx
40d867: push   eax
40d868: call   0x40e3a0
40d86d: pop    eax
40d86e: mov    ecx, ebx
40d870: cmp    cx, word ptr [0x4421fc]
40d877: jle    0x40d8ad
40d879: xchg   dword ptr [0x442200], eax
40d87f: xchg   word ptr [0x4421fc], bx
40d886: xchg   byte ptr [0x4421f8], dh
40d88c: mov    word ptr [ebp], bx
40d890: sub    cx, bx
40d893: push   eax
40d894: call   0x40e3a0
40d899: pop    eax
40d89a: xchg   dword ptr [0x442200], eax
40d8a0: xchg   word ptr [0x4421fc], bx
40d8a7: xchg   byte ptr [0x4421f8], dh
40d8ad: ret    
40d8ae: nop    
40d8af: nop    
40d8b0: cmp    ebx, 0x18
40d8b3: jge    0x40d8bb
40d8b5: call   0x40d1e0
40d8ba: ret    
40d8bb: sub    ebx, 6
40d8be: mov    dh, byte ptr [eax]
40d8c0: mov    dl, byte ptr [eax + 3]
40d8c3: mov    eax, 0x1df
40d8c8: sub    eax, ebx
40d8ca: imul   eax, eax, 0x20c
40d8d0: add    eax, ecx
40d8d2: push   dx
40d8d4: ror    edx, 0x10
40d8d7: pop    dx
40d8d9: and    dh, 0x1f
40d8dc: shr    dh, 2
40d8df: or     dh, 0x40
40d8e2: movsx  ecx, word ptr [ebp]
40d8e6: cmp    cx, bx
40d8e9: jle    0x40d934
40d8eb: mov    word ptr [ebp], bx
40d8ef: sub    cx, bx
40d8f2: push   eax
40d8f3: push   edx
40d8f4: add    dh, 5
40d8f7: mov    byte ptr [esi + eax], dh
40d8fa: mov    byte ptr [edi + eax], dl
40d8fd: dec    cx
40d8ff: je     0x40d932
40d901: sub    dh, 1
40d904: sub    eax, 0x20c
40d909: mov    byte ptr [esi + eax], dh
40d90c: mov    byte ptr [edi + eax], dl
40d90f: dec    cx
40d911: je     0x40d932
40d913: sub    dh, 1
40d916: sub    eax, 0x20c
40d91b: mov    byte ptr [esi + eax], dh
40d91e: mov    byte ptr [edi + eax], dl
40d921: dec    cx
40d923: je     0x40d932
40d925: ror    edx, 0x10
40d928: sub    eax, 0x20c
40d92d: call   0x40e3a0
40d932: pop    edx
40d933: pop    eax
40d934: add    ebp, 2
40d937: add    eax, 1
40d93a: movsx  ecx, word ptr [ebp]
40d93e: cmp    cx, bx
40d941: jle    0x40d99e
40d943: mov    word ptr [ebp], bx
40d947: sub    cx, bx
40d94a: push   eax
40d94b: push   edx
40d94c: add    dh, 4
40d94f: mov    byte ptr [esi + eax], dh
40d952: mov    byte ptr [edi + eax], dl
40d955: dec    cx
40d957: je     0x40d99c
40d959: sub    dh, 1
40d95c: sub    eax, 0x20c
40d961: mov    byte ptr [esi + eax], dh
40d964: mov    byte ptr [edi + eax], dl
40d967: dec    cx
40d969: je     0x40d99c
40d96b: sub    dh, 1
40d96e: sub    eax, 0x20c
40d973: mov    byte ptr [esi + eax], dh
40d976: mov    byte ptr [edi + eax], dl
40d979: dec    cx
40d97b: je     0x40d99c
40d97d: sub    dh, 1
40d980: sub    eax, 0x20c
40d985: mov    byte ptr [esi + eax], dh
40d988: mov    byte ptr [edi + eax], dl
40d98b: dec    cx
40d98d: je     0x40d99c
40d98f: ror    edx, 0x10
40d992: sub    eax, 0x20c
40d997: call   0x40e3a0
40d99c: pop    edx
40d99d: pop    eax
40d99e: add    ebp, 2
40d9a1: sub    ebx, 1
40d9a4: add    eax, 0x20d
40d9a9: movsx  ecx, word ptr [ebp]
40d9ad: cmp    cx, bx
40d9b0: jle    0x40da1f
40d9b2: mov    word ptr [ebp], bx
40d9b6: sub    cx, bx
40d9b9: push   eax
40d9ba: push   edx
40d9bb: add    dh, 4
40d9be: mov    byte ptr [esi + eax], dh
40d9c1: mov    byte ptr [edi + eax], dl
40d9c4: dec    cx
40d9c6: je     0x40da1d
40d9c8: sub    dh, 1
40d9cb: sub    eax, 0x20c
40d9d0: mov    byte ptr [esi + eax], dh
40d9d3: mov    byte ptr [edi + eax], dl
40d9d6: dec    cx
40d9d8: je     0x40da1d
40d9da: sub    dh, 1
40d9dd: sub    eax, 0x20c
40d9e2: mov    byte ptr [esi + eax], dh
40d9e5: mov    byte ptr [edi + eax], dl
40d9e8: dec    cx
40d9ea: je     0x40da1d
40d9ec: sub    dh, 1
40d9ef: sub    eax, 0x20c
40d9f4: mov    byte ptr [esi + eax], dh
40d9f7: mov    byte ptr [edi + eax], dl
40d9fa: dec    cx
40d9fc: je     0x40da1d
40d9fe: sub    dh, 1
40da01: sub    eax, 0x20c
40da06: mov    byte ptr [esi + eax], dh
40da09: mov    byte ptr [edi + eax], dl
40da0c: dec    cx
40da0e: je     0x40da1d
40da10: ror    edx, 0x10
40da13: sub    eax, 0x20c
40da18: call   0x40e3a0
40da1d: pop    edx
40da1e: pop    eax
40da1f: add    ebp, 2
40da22: add    eax, 1
40da25: movsx  ecx, word ptr [ebp]
40da29: cmp    cx, bx
40da2c: jle    0x40da98
40da2e: mov    word ptr [ebp], bx
40da32: sub    cx, bx
40da35: push   eax
40da36: push   edx
40da37: mov    byte ptr [esi + eax], dh
40da3a: mov    byte ptr [edi + eax], dl
40da3d: dec    cx
40da3f: je     0x40da96
40da41: add    dh, 4
40da44: sub    eax, 0x20c
40da49: mov    byte ptr [esi + eax], dh
40da4c: mov    byte ptr [edi + eax], dl
40da4f: dec    cx
40da51: je     0x40da96
40da53: sub    dh, 1
40da56: sub    eax, 0x20c
40da5b: mov    byte ptr [esi + eax], dh
40da5e: mov    byte ptr [edi + eax], dl
40da61: dec    cx
40da63: je     0x40da96
40da65: sub    dh, 1
40da68: sub    eax, 0x20c
40da6d: mov    byte ptr [esi + eax], dh
40da70: mov    byte ptr [edi + eax], dl
40da73: dec    cx
40da75: je     0x40da96
40da77: sub    dh, 1
40da7a: sub    eax, 0x20c
40da7f: mov    byte ptr [esi + eax], dh
40da82: mov    byte ptr [edi + eax], dl
40da85: dec    cx
40da87: je     0x40da96
40da89: ror    edx, 0x10
40da8c: sub    eax, 0x20c
40da91: call   0x40e3a0
40da96: pop    edx
40da97: pop    eax
40da98: add    ebp, 2
40da9b: add    ebx, 1
40da9e: sub    eax, 0x20b
40daa3: movsx  ecx, word ptr [ebp]
40daa7: cmp    cx, bx
40daaa: jle    0x40db07
40daac: mov    word ptr [ebp], bx
40dab0: sub    cx, bx
40dab3: push   eax
40dab4: push   edx
40dab5: add    dh, 4
40dab8: mov    byte ptr [esi + eax], dh
40dabb: mov    byte ptr [edi + eax], dl
40dabe: dec    cx
40dac0: je     0x40db05
40dac2: sub    dh, 1
40dac5: sub    eax, 0x20c
40daca: mov    byte ptr [esi + eax], dh
40dacd: mov    byte ptr [edi + eax], dl
40dad0: dec    cx
40dad2: je     0x40db05
40dad4: sub    dh, 1
40dad7: sub    eax, 0x20c
40dadc: mov    byte ptr [esi + eax], dh
40dadf: mov    byte ptr [edi + eax], dl
40dae2: dec    cx
40dae4: je     0x40db05
40dae6: sub    dh, 1
40dae9: sub    eax, 0x20c
40daee: mov    byte ptr [esi + eax], dh
40daf1: mov    byte ptr [edi + eax], dl
40daf4: dec    cx
40daf6: je     0x40db05
40daf8: ror    edx, 0x10
40dafb: sub    eax, 0x20c
40db00: call   0x40e3a0
40db05: pop    edx
40db06: pop    eax
40db07: add    ebp, 2
40db0a: add    eax, 1
40db0d: movsx  ecx, word ptr [ebp]
40db11: cmp    cx, bx
40db14: jle    0x40db5f
40db16: mov    word ptr [ebp], bx
40db1a: sub    cx, bx
40db1d: push   eax
40db1e: push   edx
40db1f: add    dh, 5
40db22: mov    byte ptr [esi + eax], dh
40db25: mov    byte ptr [edi + eax], dl
40db28: dec    cx
40db2a: je     0x40db5d
40db2c: sub    dh, 1
40db2f: sub    eax, 0x20c
40db34: mov    byte ptr [esi + eax], dh
40db37: mov    byte ptr [edi + eax], dl
40db3a: dec    cx
40db3c: je     0x40db5d
40db3e: sub    dh, 1
40db41: sub    eax, 0x20c
40db46: mov    byte ptr [esi + eax], dh
40db49: mov    byte ptr [edi + eax], dl
40db4c: dec    cx
40db4e: je     0x40db5d
40db50: ror    edx, 0x10
40db53: sub    eax, 0x20c
40db58: call   0x40e3a0
40db5d: pop    edx
40db5e: pop    eax
40db5f: ret    
40db60: cmp    ebx, 0x18
40db63: jge    0x40db6b
40db65: call   0x40d1e0
40db6a: ret    
40db6b: sub    ebx, 4
40db6e: mov    dh, byte ptr [eax]
40db70: mov    dl, byte ptr [eax + 3]
40db73: mov    eax, 0x1df
40db78: sub    eax, ebx
40db7a: imul   eax, eax, 0x20c
40db80: add    eax, ecx
40db82: push   dx
40db84: ror    edx, 0x10
40db87: pop    dx
40db89: and    dh, 0x1f
40db8c: shr    dh, 2
40db8f: or     dh, 0x40
40db92: movsx  ecx, word ptr [ebp]
40db96: cmp    cx, bx
40db99: jle    0x40dbf6
40db9b: mov    word ptr [ebp], bx
40db9f: sub    cx, bx
40dba2: push   eax
40dba3: push   edx
40dba4: add    dh, 4
40dba7: mov    byte ptr [esi + eax], dh
40dbaa: mov    byte ptr [edi + eax], dl
40dbad: dec    cx
40dbaf: je     0x40dbf4
40dbb1: sub    dh, 2
40dbb4: sub    eax, 0x20c
40dbb9: mov    byte ptr [esi + eax], dh
40dbbc: mov    byte ptr [edi + eax], dl
40dbbf: dec    cx
40dbc1: je     0x40dbf4
40dbc3: add    dh, 2
40dbc6: sub    eax, 0x20c
40dbcb: mov    byte ptr [esi + eax], dh
40dbce: mov    byte ptr [edi + eax], dl
40dbd1: dec    cx
40dbd3: je     0x40dbf4
40dbd5: sub    dh, 2
40dbd8: sub    eax, 0x20c
40dbdd: mov    byte ptr [esi + eax], dh
40dbe0: mov    byte ptr [edi + eax], dl
40dbe3: dec    cx
40dbe5: je     0x40dbf4
40dbe7: ror    edx, 0x10
40dbea: sub    eax, 0x20c
40dbef: call   0x40e3a0
40dbf4: pop    edx
40dbf5: pop    eax
40dbf6: add    ebp, 2
40dbf9: add    eax, 1
40dbfc: movsx  ecx, word ptr [ebp]
40dc00: cmp    cx, bx
40dc03: jle    0x40dc60
40dc05: mov    word ptr [ebp], bx
40dc09: sub    cx, bx
40dc0c: push   eax
40dc0d: push   edx
40dc0e: add    dh, 2
40dc11: mov    byte ptr [esi + eax], dh
40dc14: mov    byte ptr [edi + eax], dl
40dc17: dec    cx
40dc19: je     0x40dc5e
40dc1b: add    dh, 2
40dc1e: sub    eax, 0x20c
40dc23: mov    byte ptr [esi + eax], dh
40dc26: mov    byte ptr [edi + eax], dl
40dc29: dec    cx
40dc2b: je     0x40dc5e
40dc2d: sub    dh, 2
40dc30: sub    eax, 0x20c
40dc35: mov    byte ptr [esi + eax], dh
40dc38: mov    byte ptr [edi + eax], dl
40dc3b: dec    cx
40dc3d: je     0x40dc5e
40dc3f: add    dh, 2
40dc42: sub    eax, 0x20c
40dc47: mov    byte ptr [esi + eax], dh
40dc4a: mov    byte ptr [edi + eax], dl
40dc4d: dec    cx
40dc4f: je     0x40dc5e
40dc51: ror    edx, 0x10
40dc54: sub    eax, 0x20c
40dc59: call   0x40e3a0
40dc5e: pop    edx
40dc5f: pop    eax
40dc60: add    ebp, 2
40dc63: sub    ebx, 1
40dc66: add    eax, 0x20d
40dc6b: movsx  ecx, word ptr [ebp]
40dc6f: cmp    cx, bx
40dc72: jle    0x40dce1
40dc74: mov    word ptr [ebp], bx
40dc78: sub    cx, bx
40dc7b: push   eax
40dc7c: push   edx
40dc7d: add    dh, 2
40dc80: mov    byte ptr [esi + eax], dh
40dc83: mov    byte ptr [edi + eax], dl
40dc86: dec    cx
40dc88: je     0x40dcdf
40dc8a: add    dh, 2
40dc8d: sub    eax, 0x20c
40dc92: mov    byte ptr [esi + eax], dh
40dc95: mov    byte ptr [edi + eax], dl
40dc98: dec    cx
40dc9a: je     0x40dcdf
40dc9c: sub    dh, 2
40dc9f: sub    eax, 0x20c
40dca4: mov    byte ptr [esi + eax], dh
40dca7: mov    byte ptr [edi + eax], dl
40dcaa: dec    cx
40dcac: je     0x40dcdf
40dcae: add    dh, 2
40dcb1: sub    eax, 0x20c
40dcb6: mov    byte ptr [esi + eax], dh
40dcb9: mov    byte ptr [edi + eax], dl
40dcbc: dec    cx
40dcbe: je     0x40dcdf
40dcc0: sub    dh, 2
40dcc3: sub    eax, 0x20c
40dcc8: mov    byte ptr [esi + eax], dh
40dccb: mov    byte ptr [edi + eax], dl
40dcce: dec    cx
40dcd0: je     0x40dcdf
40dcd2: ror    edx, 0x10
40dcd5: sub    eax, 0x20c
40dcda: call   0x40e3a0
40dcdf: pop    edx
40dce0: pop    eax
40dce1: add    ebp, 2
40dce4: add    eax, 1
40dce7: movsx  ecx, word ptr [ebp]
40dceb: cmp    cx, bx
40dcee: jle    0x40dd5d
40dcf0: mov    word ptr [ebp], bx
40dcf4: sub    cx, bx
40dcf7: push   eax
40dcf8: push   edx
40dcf9: add    dh, 4
40dcfc: mov    byte ptr [esi + eax], dh
40dcff: mov    byte ptr [edi + eax], dl
40dd02: dec    cx
40dd04: je     0x40dd5b
40dd06: sub    dh, 2
40dd09: sub    eax, 0x20c
40dd0e: mov    byte ptr [esi + eax], dh
40dd11: mov    byte ptr [edi + eax], dl
40dd14: dec    cx
40dd16: je     0x40dd5b
40dd18: add    dh, 2
40dd1b: sub    eax, 0x20c
40dd20: mov    byte ptr [esi + eax], dh
40dd23: mov    byte ptr [edi + eax], dl
40dd26: dec    cx
40dd28: je     0x40dd5b
40dd2a: sub    dh, 2
40dd2d: sub    eax, 0x20c
40dd32: mov    byte ptr [esi + eax], dh
40dd35: mov    byte ptr [edi + eax], dl
40dd38: dec    cx
40dd3a: je     0x40dd5b
40dd3c: add    dh, 2
40dd3f: sub    eax, 0x20c
40dd44: mov    byte ptr [esi + eax], dh
40dd47: mov    byte ptr [edi + eax], dl
40dd4a: dec    cx
40dd4c: je     0x40dd5b
40dd4e: ror    edx, 0x10
40dd51: sub    eax, 0x20c
40dd56: call   0x40e3a0
40dd5b: pop    edx
40dd5c: pop    eax
40dd5d: add    ebp, 2
40dd60: add    ebx, 1
40dd63: sub    eax, 0x20b
40dd68: movsx  ecx, word ptr [ebp]
40dd6c: cmp    cx, bx
40dd6f: jle    0x40ddcc
40dd71: mov    word ptr [ebp], bx
40dd75: sub    cx, bx
40dd78: push   eax
40dd79: push   edx
40dd7a: add    dh, 4
40dd7d: mov    byte ptr [esi + eax], dh
40dd80: mov    byte ptr [edi + eax], dl
40dd83: dec    cx
40dd85: je     0x40ddca
40dd87: sub    dh, 2
40dd8a: sub    eax, 0x20c
40dd8f: mov    byte ptr [esi + eax], dh
40dd92: mov    byte ptr [edi + eax], dl
40dd95: dec    cx
40dd97: je     0x40ddca
40dd99: add    dh, 2
40dd9c: sub    eax, 0x20c
40dda1: mov    byte ptr [esi + eax], dh
40dda4: mov    byte ptr [edi + eax], dl
40dda7: dec    cx
40dda9: je     0x40ddca
40ddab: sub    dh, 2
40ddae: sub    eax, 0x20c
40ddb3: mov    byte ptr [esi + eax], dh
40ddb6: mov    byte ptr [edi + eax], dl
40ddb9: dec    cx
40ddbb: je     0x40ddca
40ddbd: ror    edx, 0x10
40ddc0: sub    eax, 0x20c
40ddc5: call   0x40e3a0
40ddca: pop    edx
40ddcb: pop    eax
40ddcc: add    ebp, 2
40ddcf: add    eax, 1
40ddd2: movsx  ecx, word ptr [ebp]
40ddd6: cmp    cx, bx
40ddd9: jle    0x40de36
40dddb: mov    word ptr [ebp], bx
40dddf: sub    cx, bx
40dde2: push   eax
40dde3: push   edx
40dde4: add    dh, 2
40dde7: mov    byte ptr [esi + eax], dh
40ddea: mov    byte ptr [edi + eax], dl
40dded: dec    cx
40ddef: je     0x40de34
40ddf1: sub    dh, 2
40ddf4: sub    eax, 0x20c
40ddf9: mov    byte ptr [esi + eax], dh
40ddfc: mov    byte ptr [edi + eax], dl
40ddff: dec    cx
40de01: je     0x40de34
40de03: add    dh, 2
40de06: sub    eax, 0x20c
40de0b: mov    byte ptr [esi + eax], dh
40de0e: mov    byte ptr [edi + eax], dl
40de11: dec    cx
40de13: je     0x40de34
40de15: sub    dh, 2
40de18: sub    eax, 0x20c
40de1d: mov    byte ptr [esi + eax], dh
40de20: mov    byte ptr [edi + eax], dl
40de23: dec    cx
40de25: je     0x40de34
40de27: ror    edx, 0x10
40de2a: sub    eax, 0x20c
40de2f: call   0x40e3a0
40de34: pop    edx
40de35: pop    eax
40de36: ret    
40de37: nop    
40de38: nop    
40de39: nop    
40de3a: nop    
40de3b: nop    
40de3c: nop    
40de3d: nop    
40de3e: nop    
40de3f: nop    
40de40: cmp    ebx, 0x18
40de43: jge    0x40de4b
40de45: call   0x40d1e0
40de4a: ret    
40de4b: sub    ebx, 6
40de4e: mov    dh, byte ptr [eax]
40de50: mov    dl, byte ptr [eax + 3]
40de53: mov    eax, 0x1df
40de58: sub    eax, ebx
40de5a: imul   eax, eax, 0x20c
40de60: add    eax, ecx
40de62: push   dx
40de64: ror    edx, 0x10
40de67: pop    dx
40de69: and    dh, 0x1f
40de6c: shr    dh, 1
40de6e: or     dh, 0x30
40de71: movsx  ecx, word ptr [ebp]
40de75: cmp    cx, bx
40de78: jle    0x40deca
40de7a: mov    word ptr [ebp], bx
40de7e: sub    cx, bx
40de81: push   eax
40de82: push   edx
40de83: mov    byte ptr [esi + eax], 0x14
40de87: mov    byte ptr [edi + eax], dl
40de8a: dec    cx
40de8c: je     0x40dec8
40de8e: sub    eax, 0x20c
40de93: mov    byte ptr [esi + eax], dh
40de96: mov    byte ptr [edi + eax], dl
40de99: dec    cx
40de9b: je     0x40dec8
40de9d: sub    eax, 0x20c
40dea2: mov    byte ptr [esi + eax], dh
40dea5: mov    byte ptr [edi + eax], dl
40dea8: dec    cx
40deaa: je     0x40dec8
40deac: sub    eax, 0x20c
40deb1: mov    byte ptr [esi + eax], dh
40deb4: mov    byte ptr [edi + eax], dl
40deb7: dec    cx
40deb9: je     0x40dec8
40debb: ror    edx, 0x10
40debe: sub    eax, 0x20c
40dec3: call   0x40e3a0
40dec8: pop    edx
40dec9: pop    eax
40deca: add    ebp, 2
40decd: add    eax, 1
40ded0: movsx  ecx, word ptr [ebp]
40ded4: cmp    cx, bx
40ded7: jle    0x40df29
40ded9: mov    word ptr [ebp], bx
40dedd: sub    cx, bx
40dee0: push   eax
40dee1: push   edx
40dee2: mov    byte ptr [esi + eax], 0x14
40dee6: mov    byte ptr [edi + eax], dl
40dee9: dec    cx
40deeb: je     0x40df27
40deed: sub    eax, 0x20c
40def2: mov    byte ptr [esi + eax], dh
40def5: mov    byte ptr [edi + eax], dl
40def8: dec    cx
40defa: je     0x40df27
40defc: sub    eax, 0x20c
40df01: mov    byte ptr [esi + eax], dh
40df04: mov    byte ptr [edi + eax], dl
40df07: dec    cx
40df09: je     0x40df27
40df0b: sub    eax, 0x20c
40df10: mov    byte ptr [esi + eax], dh
40df13: mov    byte ptr [edi + eax], dl
40df16: dec    cx
40df18: je     0x40df27
40df1a: ror    edx, 0x10
40df1d: sub    eax, 0x20c
40df22: call   0x40e3a0
40df27: pop    edx
40df28: pop    eax
40df29: add    ebp, 2
40df2c: sub    ebx, 1
40df2f: add    eax, 0x20d
40df34: movsx  ecx, word ptr [ebp]
40df38: cmp    cx, bx
40df3b: jle    0x40df9e
40df3d: mov    word ptr [ebp], bx
40df41: sub    cx, bx
40df44: push   eax
40df45: push   edx
40df46: mov    byte ptr [esi + eax], 0x14
40df4a: mov    byte ptr [edi + eax], dl
40df4d: dec    cx
40df4f: je     0x40df9c
40df51: sub    eax, 0x20c
40df56: mov    byte ptr [esi + eax], 0x12
40df5a: mov    byte ptr [edi + eax], dl
40df5d: dec    cx
40df5f: je     0x40df9c
40df61: sub    eax, 0x20c
40df66: mov    byte ptr [esi + eax], 0x14
40df6a: mov    byte ptr [edi + eax], dl
40df6d: dec    cx
40df6f: je     0x40df9c
40df71: sub    eax, 0x20c
40df76: mov    byte ptr [esi + eax], dh
40df79: mov    byte ptr [edi + eax], dl
40df7c: dec    cx
40df7e: je     0x40df9c
40df80: sub    eax, 0x20c
40df85: mov    byte ptr [esi + eax], dh
40df88: mov    byte ptr [edi + eax], dl
40df8b: dec    cx
40df8d: je     0x40df9c
40df8f: ror    edx, 0x10
40df92: sub    eax, 0x20c
40df97: call   0x40e3a0
40df9c: pop    edx
40df9d: pop    eax
40df9e: add    ebp, 2
40dfa1: add    eax, 1
40dfa4: sub    dh, 8
40dfa7: movsx  ecx, word ptr [ebp]
40dfab: cmp    cx, bx
40dfae: jle    0x40e011
40dfb0: mov    word ptr [ebp], bx
40dfb4: sub    cx, bx
40dfb7: push   eax
40dfb8: push   edx
40dfb9: mov    byte ptr [esi + eax], 0x14
40dfbd: mov    byte ptr [edi + eax], dl
40dfc0: dec    cx
40dfc2: je     0x40e00f
40dfc4: sub    eax, 0x20c
40dfc9: mov    byte ptr [esi + eax], 0x12
40dfcd: mov    byte ptr [edi + eax], dl
40dfd0: dec    cx
40dfd2: je     0x40e00f
40dfd4: sub    eax, 0x20c
40dfd9: mov    byte ptr [esi + eax], 0x14
40dfdd: mov    byte ptr [edi + eax], dl
40dfe0: dec    cx
40dfe2: je     0x40e00f
40dfe4: sub    eax, 0x20c
40dfe9: mov    byte ptr [esi + eax], dh
40dfec: mov    byte ptr [edi + eax], dl
40dfef: dec    cx
40dff1: je     0x40e00f
40dff3: sub    eax, 0x20c
40dff8: mov    byte ptr [esi + eax], dh
40dffb: mov    byte ptr [edi + eax], dl
40dffe: dec    cx
40e000: je     0x40e00f
40e002: ror    edx, 0x10
40e005: sub    eax, 0x20c
40e00a: call   0x40e3a0
40e00f: pop    edx
40e010: pop    eax
40e011: add    ebp, 2
40e014: add    ebx, 1
40e017: sub    eax, 0x20b
40e01c: movsx  ecx, word ptr [ebp]
40e020: cmp    cx, bx
40e023: jle    0x40e075
40e025: mov    word ptr [ebp], bx
40e029: sub    cx, bx
40e02c: push   eax
40e02d: push   edx
40e02e: mov    byte ptr [esi + eax], 0x14
40e032: mov    byte ptr [edi + eax], dl
40e035: dec    cx
40e037: je     0x40e073
40e039: sub    eax, 0x20c
40e03e: mov    byte ptr [esi + eax], dh
40e041: mov    byte ptr [edi + eax], dl
40e044: dec    cx
40e046: je     0x40e073
40e048: sub    eax, 0x20c
40e04d: mov    byte ptr [esi + eax], dh
40e050: mov    byte ptr [edi + eax], dl
40e053: dec    cx
40e055: je     0x40e073
40e057: sub    eax, 0x20c
40e05c: mov    byte ptr [esi + eax], dh
40e05f: mov    byte ptr [edi + eax], dl
40e062: dec    cx
40e064: je     0x40e073
40e066: ror    edx, 0x10
40e069: sub    eax, 0x20c
40e06e: call   0x40e3a0
40e073: pop    edx
40e074: pop    eax
40e075: add    ebp, 2
40e078: add    eax, 1
40e07b: movsx  ecx, word ptr [ebp]
40e07f: cmp    cx, bx
40e082: jle    0x40e0d4
40e084: mov    word ptr [ebp], bx
40e088: sub    cx, bx
40e08b: push   eax
40e08c: push   edx
40e08d: mov    byte ptr [esi + eax], 0x14
40e091: mov    byte ptr [edi + eax], dl
40e094: dec    cx
40e096: je     0x40e0d2
40e098: sub    eax, 0x20c
40e09d: mov    byte ptr [esi + eax], dh
40e0a0: mov    byte ptr [edi + eax], dl
40e0a3: dec    cx
40e0a5: je     0x40e0d2
40e0a7: sub    eax, 0x20c
40e0ac: mov    byte ptr [esi + eax], dh
40e0af: mov    byte ptr [edi + eax], dl
40e0b2: dec    cx
40e0b4: je     0x40e0d2
40e0b6: sub    eax, 0x20c
40e0bb: mov    byte ptr [esi + eax], dh
40e0be: mov    byte ptr [edi + eax], dl
40e0c1: dec    cx
40e0c3: je     0x40e0d2
40e0c5: ror    edx, 0x10
40e0c8: sub    eax, 0x20c
40e0cd: call   0x40e3a0
40e0d2: pop    edx
40e0d3: pop    eax
40e0d4: ret    
40e0d5: nop    
40e0d6: nop    
40e0d7: nop    
40e0d8: nop    
40e0d9: nop    
40e0da: nop    
40e0db: nop    
40e0dc: nop    
40e0dd: nop    
40e0de: nop    
40e0df: nop    
40e0e0: cmp    ebx, 0x18
40e0e3: jge    0x40e0eb
40e0e5: call   0x40d1e0
40e0ea: ret    
40e0eb: sub    ebx, 5
40e0ee: mov    dh, byte ptr [eax]
40e0f0: mov    dl, byte ptr [eax + 3]
40e0f3: mov    eax, 0x1df
40e0f8: sub    eax, ebx
40e0fa: imul   eax, eax, 0x20c
40e100: add    eax, ecx
40e102: push   dx
40e104: ror    edx, 0x10
40e107: pop    dx
40e109: and    dh, 0x1f
40e10c: shr    dh, 1
40e10e: or     dh, 0x20
40e111: movsx  ecx, word ptr [ebp]
40e115: cmp    cx, bx
40e118: jle    0x40e178
40e11a: mov    word ptr [ebp], bx
40e11e: sub    cx, bx
40e121: push   eax
40e122: push   edx
40e123: mov    byte ptr [esi + eax], dh
40e126: mov    byte ptr [edi + eax], dl
40e129: dec    cx
40e12b: je     0x40e176
40e12d: sub    eax, 0x20c
40e132: mov    byte ptr [esi + eax], dh
40e135: mov    byte ptr [edi + eax], dl
40e138: dec    cx
40e13a: je     0x40e176
40e13c: sub    eax, 0x20c
40e141: mov    byte ptr [esi + eax], dh
40e144: mov    byte ptr [edi + eax], dl
40e147: dec    cx
40e149: je     0x40e176
40e14b: sub    eax, 0x20c
40e150: mov    byte ptr [esi + eax], dh
40e153: mov    byte ptr [edi + eax], dl
40e156: dec    cx
40e158: je     0x40e176
40e15a: sub    eax, 0x20c
40e15f: mov    byte ptr [esi + eax], dh
40e162: mov    byte ptr [edi + eax], dl
40e165: dec    cx
40e167: je     0x40e176
40e169: ror    edx, 0x10
40e16c: sub    eax, 0x20c
40e171: call   0x40e3a0
40e176: pop    edx
40e177: pop    eax
40e178: add    ebp, 2
40e17b: add    eax, 1
40e17e: movsx  ecx, word ptr [ebp]
40e182: cmp    cx, bx
40e185: jle    0x40e1e5
40e187: mov    word ptr [ebp], bx
40e18b: sub    cx, bx
40e18e: push   eax
40e18f: push   edx
40e190: mov    byte ptr [esi + eax], dh
40e193: mov    byte ptr [edi + eax], dl
40e196: dec    cx
40e198: je     0x40e1e3
40e19a: sub    eax, 0x20c
40e19f: mov    byte ptr [esi + eax], dh
40e1a2: mov    byte ptr [edi + eax], dl
40e1a5: dec    cx
40e1a7: je     0x40e1e3
40e1a9: sub    eax, 0x20c
40e1ae: mov    byte ptr [esi + eax], dh
40e1b1: mov    byte ptr [edi + eax], dl
40e1b4: dec    cx
40e1b6: je     0x40e1e3
40e1b8: sub    eax, 0x20c
40e1bd: mov    byte ptr [esi + eax], dh
40e1c0: mov    byte ptr [edi + eax], dl
40e1c3: dec    cx
40e1c5: je     0x40e1e3
40e1c7: sub    eax, 0x20c
40e1cc: mov    byte ptr [esi + eax], dh
40e1cf: mov    byte ptr [edi + eax], dl
40e1d2: dec    cx
40e1d4: je     0x40e1e3
40e1d6: ror    edx, 0x10
40e1d9: sub    eax, 0x20c
40e1de: call   0x40e3a0
40e1e3: pop    edx
40e1e4: pop    eax
40e1e5: add    ebp, 2
40e1e8: add    eax, 1
40e1eb: movsx  ecx, word ptr [ebp]
40e1ef: cmp    cx, bx
40e1f2: jle    0x40e252
40e1f4: mov    word ptr [ebp], bx
40e1f8: sub    cx, bx
40e1fb: push   eax
40e1fc: push   edx
40e1fd: mov    byte ptr [esi + eax], dh
40e200: mov    byte ptr [edi + eax], dl
40e203: dec    cx
40e205: je     0x40e250
40e207: sub    eax, 0x20c
40e20c: mov    byte ptr [esi + eax], dh
40e20f: mov    byte ptr [edi + eax], dl
40e212: dec    cx
40e214: je     0x40e250
40e216: sub    eax, 0x20c
40e21b: mov    byte ptr [esi + eax], dh
40e21e: mov    byte ptr [edi + eax], dl
40e221: dec    cx
40e223: je     0x40e250
40e225: sub    eax, 0x20c
40e22a: mov    byte ptr [esi + eax], dh
40e22d: mov    byte ptr [edi + eax], dl
40e230: dec    cx
40e232: je     0x40e250
40e234: sub    eax, 0x20c
40e239: mov    byte ptr [esi + eax], dh
40e23c: mov    byte ptr [edi + eax], dl
40e23f: dec    cx
40e241: je     0x40e250
40e243: ror    edx, 0x10
40e246: sub    eax, 0x20c
40e24b: call   0x40e3a0
40e250: pop    edx
40e251: pop    eax
40e252: add    ebp, 2
40e255: add    eax, 1
40e258: movsx  ecx, word ptr [ebp]
40e25c: cmp    cx, bx
40e25f: jle    0x40e2bf
40e261: mov    word ptr [ebp], bx
40e265: sub    cx, bx
40e268: push   eax
40e269: push   edx
40e26a: mov    byte ptr [esi + eax], dh
40e26d: mov    byte ptr [edi + eax], dl
40e270: dec    cx
40e272: je     0x40e2bd
40e274: sub    eax, 0x20c
40e279: mov    byte ptr [esi + eax], dh
40e27c: mov    byte ptr [edi + eax], dl
40e27f: dec    cx
40e281: je     0x40e2bd
40e283: sub    eax, 0x20c
40e288: mov    byte ptr [esi + eax], dh
40e28b: mov    byte ptr [edi + eax], dl
40e28e: dec    cx
40e290: je     0x40e2bd
40e292: sub    eax, 0x20c
40e297: mov    byte ptr [esi + eax], dh
40e29a: mov    byte ptr [edi + eax], dl
40e29d: dec    cx
40e29f: je     0x40e2bd
40e2a1: sub    eax, 0x20c
40e2a6: mov    byte ptr [esi + eax], dh
40e2a9: mov    byte ptr [edi + eax], dl
40e2ac: dec    cx
40e2ae: je     0x40e2bd
40e2b0: ror    edx, 0x10
40e2b3: sub    eax, 0x20c
40e2b8: call   0x40e3a0
40e2bd: pop    edx
40e2be: pop    eax
40e2bf: add    ebp, 2
40e2c2: add    eax, 1
40e2c5: movsx  ecx, word ptr [ebp]
40e2c9: cmp    cx, bx
40e2cc: jle    0x40e32c
40e2ce: mov    word ptr [ebp], bx
40e2d2: sub    cx, bx
40e2d5: push   eax
40e2d6: push   edx
40e2d7: mov    byte ptr [esi + eax], dh
40e2da: mov    byte ptr [edi + eax], dl
40e2dd: dec    cx
40e2df: je     0x40e32a
40e2e1: sub    eax, 0x20c
40e2e6: mov    byte ptr [esi + eax], dh
40e2e9: mov    byte ptr [edi + eax], dl
40e2ec: dec    cx
40e2ee: je     0x40e32a
40e2f0: sub    eax, 0x20c
40e2f5: mov    byte ptr [esi + eax], dh
40e2f8: mov    byte ptr [edi + eax], dl
40e2fb: dec    cx
40e2fd: je     0x40e32a
40e2ff: sub    eax, 0x20c
40e304: mov    byte ptr [esi + eax], dh
40e307: mov    byte ptr [edi + eax], dl
40e30a: dec    cx
40e30c: je     0x40e32a
40e30e: sub    eax, 0x20c
40e313: mov    byte ptr [esi + eax], dh
40e316: mov    byte ptr [edi + eax], dl
40e319: dec    cx
40e31b: je     0x40e32a
40e31d: ror    edx, 0x10
40e320: sub    eax, 0x20c
40e325: call   0x40e3a0
40e32a: pop    edx
40e32b: pop    eax
40e32c: add    ebp, 2
40e32f: add    eax, 1
40e332: movsx  ecx, word ptr [ebp]
40e336: cmp    cx, bx
40e339: jle    0x40e399
40e33b: mov    word ptr [ebp], bx
40e33f: sub    cx, bx
40e342: push   eax
40e343: push   edx
40e344: mov    byte ptr [esi + eax], dh
40e347: mov    byte ptr [edi + eax], dl
40e34a: dec    cx
40e34c: je     0x40e397
40e34e: sub    eax, 0x20c
40e353: mov    byte ptr [esi + eax], dh
40e356: mov    byte ptr [edi + eax], dl
40e359: dec    cx
40e35b: je     0x40e397
40e35d: sub    eax, 0x20c
40e362: mov    byte ptr [esi + eax], dh
40e365: mov    byte ptr [edi + eax], dl
40e368: dec    cx
40e36a: je     0x40e397
40e36c: sub    eax, 0x20c
40e371: mov    byte ptr [esi + eax], dh
40e374: mov    byte ptr [edi + eax], dl
40e377: dec    cx
40e379: je     0x40e397
40e37b: sub    eax, 0x20c
40e380: mov    byte ptr [esi + eax], dh
40e383: mov    byte ptr [edi + eax], dl
40e386: dec    cx
40e388: je     0x40e397
40e38a: ror    edx, 0x10
40e38d: sub    eax, 0x20c
40e392: call   0x40e3a0
40e397: pop    edx
40e398: pop    eax
40e399: ret    
40e39a: nop    
40e39b: nop    
40e39c: nop    
40e39d: nop    
40e39e: nop    
40e39f: nop    
40e3a0: neg    ecx
40e3a2: add    ecx, 0x94
40e3a8: imul   ecx, ecx, 0xb
40e3ab: add    ecx, 0x40e3b3
40e3b1: jmp    ecx
40e3b3: mov    byte ptr [esi + eax], dh
40e3b6: mov    byte ptr [edi + eax], dl
40e3b9: sub    eax, 0x20c
40e3be: mov    byte ptr [esi + eax], dh
40e3c1: mov    byte ptr [edi + eax], dl
40e3c4: sub    eax, 0x20c
40e3c9: mov    byte ptr [esi + eax], dh
40e3cc: mov    byte ptr [edi + eax], dl
40e3cf: sub    eax, 0x20c
40e3d4: mov    byte ptr [esi + eax], dh
40e3d7: mov    byte ptr [edi + eax], dl
40e3da: sub    eax, 0x20c
40e3df: mov    byte ptr [esi + eax], dh
40e3e2: mov    byte ptr [edi + eax], dl
40e3e5: sub    eax, 0x20c
40e3ea: mov    byte ptr [esi + eax], dh
40e3ed: mov    byte ptr [edi + eax], dl
40e3f0: sub    eax, 0x20c
40e3f5: mov    byte ptr [esi + eax], dh
40e3f8: mov    byte ptr [edi + eax], dl
40e3fb: sub    eax, 0x20c
40e400: mov    byte ptr [esi + eax], dh
40e403: mov    byte ptr [edi + eax], dl
40e406: sub    eax, 0x20c
40e40b: mov    byte ptr [esi + eax], dh
40e40e: mov    byte ptr [edi + eax], dl
40e411: sub    eax, 0x20c
40e416: mov    byte ptr [esi + eax], dh
40e419: mov    byte ptr [edi + eax], dl
40e41c: sub    eax, 0x20c
40e421: mov    byte ptr [esi + eax], dh
40e424: mov    byte ptr [edi + eax], dl
40e427: sub    eax, 0x20c
40e42c: mov    byte ptr [esi + eax], dh
40e42f: mov    byte ptr [edi + eax], dl
40e432: sub    eax, 0x20c
40e437: mov    byte ptr [esi + eax], dh
40e43a: mov    byte ptr [edi + eax], dl
40e43d: sub    eax, 0x20c
40e442: mov    byte ptr [esi + eax], dh
40e445: mov    byte ptr [edi + eax], dl
40e448: sub    eax, 0x20c
40e44d: mov    byte ptr [esi + eax], dh
40e450: mov    byte ptr [edi + eax], dl
40e453: sub    eax, 0x20c
40e458: mov    byte ptr [esi + eax], dh
40e45b: mov    byte ptr [edi + eax], dl
40e45e: sub    eax, 0x20c
40e463: mov    byte ptr [esi + eax], dh
40e466: mov    byte ptr [edi + eax], dl
40e469: sub    eax, 0x20c
40e46e: mov    byte ptr [esi + eax], dh
40e471: mov    byte ptr [edi + eax], dl
40e474: sub    eax, 0x20c
40e479: mov    byte ptr [esi + eax], dh
40e47c: mov    byte ptr [edi + eax], dl
40e47f: sub    eax, 0x20c
40e484: mov    byte ptr [esi + eax], dh
40e487: mov    byte ptr [edi + eax], dl
40e48a: sub    eax, 0x20c
40e48f: mov    byte ptr [esi + eax], dh
40e492: mov    byte ptr [edi + eax], dl
40e495: sub    eax, 0x20c
40e49a: mov    byte ptr [esi + eax], dh
40e49d: mov    byte ptr [edi + eax], dl
40e4a0: sub    eax, 0x20c
40e4a5: mov    byte ptr [esi + eax], dh
40e4a8: mov    byte ptr [edi + eax], dl
40e4ab: sub    eax, 0x20c
40e4b0: mov    byte ptr [esi + eax], dh
40e4b3: mov    byte ptr [edi + eax], dl
40e4b6: sub    eax, 0x20c
40e4bb: mov    byte ptr [esi + eax], dh
40e4be: mov    byte ptr [edi + eax], dl
40e4c1: sub    eax, 0x20c
40e4c6: mov    byte ptr [esi + eax], dh
40e4c9: mov    byte ptr [edi + eax], dl
40e4cc: sub    eax, 0x20c
40e4d1: mov    byte ptr [esi + eax], dh
40e4d4: mov    byte ptr [edi + eax], dl
40e4d7: sub    eax, 0x20c
40e4dc: mov    byte ptr [esi + eax], dh
40e4df: mov    byte ptr [edi + eax], dl
40e4e2: sub    eax, 0x20c
40e4e7: mov    byte ptr [esi + eax], dh
40e4ea: mov    byte ptr [edi + eax], dl
40e4ed: sub    eax, 0x20c
40e4f2: mov    byte ptr [esi + eax], dh
40e4f5: mov    byte ptr [edi + eax], dl
40e4f8: sub    eax, 0x20c
40e4fd: mov    byte ptr [esi + eax], dh
40e500: mov    byte ptr [edi + eax], dl
40e503: sub    eax, 0x20c
40e508: mov    byte ptr [esi + eax], dh
40e50b: mov    byte ptr [edi + eax], dl
40e50e: sub    eax, 0x20c
40e513: mov    byte ptr [esi + eax], dh
40e516: mov    byte ptr [edi + eax], dl
40e519: sub    eax, 0x20c
40e51e: mov    byte ptr [esi + eax], dh
40e521: mov    byte ptr [edi + eax], dl
40e524: sub    eax, 0x20c
40e529: mov    byte ptr [esi + eax], dh
40e52c: mov    byte ptr [edi + eax], dl
40e52f: sub    eax, 0x20c
40e534: mov    byte ptr [esi + eax], dh
40e537: mov    byte ptr [edi + eax], dl
40e53a: sub    eax, 0x20c
40e53f: mov    byte ptr [esi + eax], dh
40e542: mov    byte ptr [edi + eax], dl
40e545: sub    eax, 0x20c
40e54a: mov    byte ptr [esi + eax], dh
40e54d: mov    byte ptr [edi + eax], dl
40e550: sub    eax, 0x20c
40e555: mov    byte ptr [esi + eax], dh
40e558: mov    byte ptr [edi + eax], dl
40e55b: sub    eax, 0x20c
40e560: mov    byte ptr [esi + eax], dh
40e563: mov    byte ptr [edi + eax], dl
40e566: sub    eax, 0x20c
40e56b: mov    byte ptr [esi + eax], dh
40e56e: mov    byte ptr [edi + eax], dl
40e571: sub    eax, 0x20c
40e576: mov    byte ptr [esi + eax], dh
40e579: mov    byte ptr [edi + eax], dl
40e57c: sub    eax, 0x20c
40e581: mov    byte ptr [esi + eax], dh
40e584: mov    byte ptr [edi + eax], dl
40e587: sub    eax, 0x20c
40e58c: mov    byte ptr [esi + eax], dh
40e58f: mov    byte ptr [edi + eax], dl
40e592: sub    eax, 0x20c
40e597: mov    byte ptr [esi + eax], dh
40e59a: mov    byte ptr [edi + eax], dl
40e59d: sub    eax, 0x20c
40e5a2: mov    byte ptr [esi + eax], dh
40e5a5: mov    byte ptr [edi + eax], dl
40e5a8: sub    eax, 0x20c
40e5ad: mov    byte ptr [esi + eax], dh
40e5b0: mov    byte ptr [edi + eax], dl
40e5b3: sub    eax, 0x20c
40e5b8: mov    byte ptr [esi + eax], dh
40e5bb: mov    byte ptr [edi + eax], dl
40e5be: sub    eax, 0x20c
40e5c3: mov    byte ptr [esi + eax], dh
40e5c6: mov    byte ptr [edi + eax], dl
40e5c9: sub    eax, 0x20c
40e5ce: mov    byte ptr [esi + eax], dh
40e5d1: mov    byte ptr [edi + eax], dl
40e5d4: sub    eax, 0x20c
40e5d9: mov    byte ptr [esi + eax], dh
40e5dc: mov    byte ptr [edi + eax], dl
40e5df: sub    eax, 0x20c
40e5e4: mov    byte ptr [esi + eax], dh
40e5e7: mov    byte ptr [edi + eax], dl
40e5ea: sub    eax, 0x20c
40e5ef: mov    byte ptr [esi + eax], dh
40e5f2: mov    byte ptr [edi + eax], dl
40e5f5: sub    eax, 0x20c
40e5fa: mov    byte ptr [esi + eax], dh
40e5fd: mov    byte ptr [edi + eax], dl
40e600: sub    eax, 0x20c
40e605: mov    byte ptr [esi + eax], dh
40e608: mov    byte ptr [edi + eax], dl
40e60b: sub    eax, 0x20c
40e610: mov    byte ptr [esi + eax], dh
40e613: mov    byte ptr [edi + eax], dl
40e616: sub    eax, 0x20c
40e61b: mov    byte ptr [esi + eax], dh
40e61e: mov    byte ptr [edi + eax], dl
40e621: sub    eax, 0x20c
40e626: mov    byte ptr [esi + eax], dh
40e629: mov    byte ptr [edi + eax], dl
40e62c: sub    eax, 0x20c
40e631: mov    byte ptr [esi + eax], dh
40e634: mov    byte ptr [edi + eax], dl
40e637: sub    eax, 0x20c
40e63c: mov    byte ptr [esi + eax], dh
40e63f: mov    byte ptr [edi + eax], dl
40e642: sub    eax, 0x20c
40e647: mov    byte ptr [esi + eax], dh
40e64a: mov    byte ptr [edi + eax], dl
40e64d: sub    eax, 0x20c
40e652: mov    byte ptr [esi + eax], dh
40e655: mov    byte ptr [edi + eax], dl
40e658: sub    eax, 0x20c
40e65d: mov    byte ptr [esi + eax], dh
40e660: mov    byte ptr [edi + eax], dl
40e663: sub    eax, 0x20c
40e668: mov    byte ptr [esi + eax], dh
40e66b: mov    byte ptr [edi + eax], dl
40e66e: sub    eax, 0x20c
40e673: mov    byte ptr [esi + eax], dh
40e676: mov    byte ptr [edi + eax], dl
40e679: sub    eax, 0x20c
40e67e: mov    byte ptr [esi + eax], dh
40e681: mov    byte ptr [edi + eax], dl
40e684: sub    eax, 0x20c
40e689: mov    byte ptr [esi + eax], dh
40e68c: mov    byte ptr [edi + eax], dl
40e68f: sub    eax, 0x20c
40e694: mov    byte ptr [esi + eax], dh
40e697: mov    byte ptr [edi + eax], dl
40e69a: sub    eax, 0x20c
40e69f: mov    byte ptr [esi + eax], dh
40e6a2: mov    byte ptr [edi + eax], dl
40e6a5: sub    eax, 0x20c
40e6aa: mov    byte ptr [esi + eax], dh
40e6ad: mov    byte ptr [edi + eax], dl
40e6b0: sub    eax, 0x20c
40e6b5: mov    byte ptr [esi + eax], dh
40e6b8: mov    byte ptr [edi + eax], dl
40e6bb: sub    eax, 0x20c
40e6c0: mov    byte ptr [esi + eax], dh
40e6c3: mov    byte ptr [edi + eax], dl
40e6c6: sub    eax, 0x20c
40e6cb: mov    byte ptr [esi + eax], dh
40e6ce: mov    byte ptr [edi + eax], dl
40e6d1: sub    eax, 0x20c
40e6d6: mov    byte ptr [esi + eax], dh
40e6d9: mov    byte ptr [edi + eax], dl
40e6dc: sub    eax, 0x20c
40e6e1: mov    byte ptr [esi + eax], dh
40e6e4: mov    byte ptr [edi + eax], dl
40e6e7: sub    eax, 0x20c
40e6ec: mov    byte ptr [esi + eax], dh
40e6ef: mov    byte ptr [edi + eax], dl
40e6f2: sub    eax, 0x20c
40e6f7: mov    byte ptr [esi + eax], dh
40e6fa: mov    byte ptr [edi + eax], dl
40e6fd: sub    eax, 0x20c
40e702: mov    byte ptr [esi + eax], dh
40e705: mov    byte ptr [edi + eax], dl
40e708: sub    eax, 0x20c
40e70d: mov    byte ptr [esi + eax], dh
40e710: mov    byte ptr [edi + eax], dl
40e713: sub    eax, 0x20c
40e718: mov    byte ptr [esi + eax], dh
40e71b: mov    byte ptr [edi + eax], dl
40e71e: sub    eax, 0x20c
40e723: mov    byte ptr [esi + eax], dh
40e726: mov    byte ptr [edi + eax], dl
40e729: sub    eax, 0x20c
40e72e: mov    byte ptr [esi + eax], dh
40e731: mov    byte ptr [edi + eax], dl
40e734: sub    eax, 0x20c
40e739: mov    byte ptr [esi + eax], dh
40e73c: mov    byte ptr [edi + eax], dl
40e73f: sub    eax, 0x20c
40e744: mov    byte ptr [esi + eax], dh
40e747: mov    byte ptr [edi + eax], dl
40e74a: sub    eax, 0x20c
40e74f: mov    byte ptr [esi + eax], dh
40e752: mov    byte ptr [edi + eax], dl
40e755: sub    eax, 0x20c
40e75a: mov    byte ptr [esi + eax], dh
40e75d: mov    byte ptr [edi + eax], dl
40e760: sub    eax, 0x20c
40e765: mov    byte ptr [esi + eax], dh
40e768: mov    byte ptr [edi + eax], dl
40e76b: sub    eax, 0x20c
40e770: mov    byte ptr [esi + eax], dh
40e773: mov    byte ptr [edi + eax], dl
40e776: sub    eax, 0x20c
40e77b: mov    byte ptr [esi + eax], dh
40e77e: mov    byte ptr [edi + eax], dl
40e781: sub    eax, 0x20c
40e786: mov    byte ptr [esi + eax], dh
40e789: mov    byte ptr [edi + eax], dl
40e78c: sub    eax, 0x20c
40e791: mov    byte ptr [esi + eax], dh
40e794: mov    byte ptr [edi + eax], dl
40e797: sub    eax, 0x20c
40e79c: mov    byte ptr [esi + eax], dh
40e79f: mov    byte ptr [edi + eax], dl
40e7a2: sub    eax, 0x20c
40e7a7: mov    byte ptr [esi + eax], dh
40e7aa: mov    byte ptr [edi + eax], dl
40e7ad: sub    eax, 0x20c
40e7b2: mov    byte ptr [esi + eax], dh
40e7b5: mov    byte ptr [edi + eax], dl
40e7b8: sub    eax, 0x20c
40e7bd: mov    byte ptr [esi + eax], dh
40e7c0: mov    byte ptr [edi + eax], dl
40e7c3: sub    eax, 0x20c
40e7c8: mov    byte ptr [esi + eax], dh
40e7cb: mov    byte ptr [edi + eax], dl
40e7ce: sub    eax, 0x20c
40e7d3: mov    byte ptr [esi + eax], dh
40e7d6: mov    byte ptr [edi + eax], dl
40e7d9: sub    eax, 0x20c
40e7de: mov    byte ptr [esi + eax], dh
40e7e1: mov    byte ptr [edi + eax], dl
40e7e4: sub    eax, 0x20c
40e7e9: mov    byte ptr [esi + eax], dh
40e7ec: mov    byte ptr [edi + eax], dl
40e7ef: sub    eax, 0x20c
40e7f4: mov    byte ptr [esi + eax], dh
40e7f7: mov    byte ptr [edi + eax], dl
40e7fa: sub    eax, 0x20c
40e7ff: mov    byte ptr [esi + eax], dh
40e802: mov    byte ptr [edi + eax], dl
40e805: sub    eax, 0x20c
40e80a: mov    byte ptr [esi + eax], dh
40e80d: mov    byte ptr [edi + eax], dl
40e810: sub    eax, 0x20c
40e815: mov    byte ptr [esi + eax], dh
40e818: mov    byte ptr [edi + eax], dl
40e81b: sub    eax, 0x20c
40e820: mov    byte ptr [esi + eax], dh
40e823: mov    byte ptr [edi + eax], dl
40e826: sub    eax, 0x20c
40e82b: mov    byte ptr [esi + eax], dh
40e82e: mov    byte ptr [edi + eax], dl
40e831: sub    eax, 0x20c
40e836: mov    byte ptr [esi + eax], dh
40e839: mov    byte ptr [edi + eax], dl
40e83c: sub    eax, 0x20c
40e841: mov    byte ptr [esi + eax], dh
40e844: mov    byte ptr [edi + eax], dl
40e847: sub    eax, 0x20c
40e84c: mov    byte ptr [esi + eax], dh
40e84f: mov    byte ptr [edi + eax], dl
40e852: sub    eax, 0x20c
40e857: mov    byte ptr [esi + eax], dh
40e85a: mov    byte ptr [edi + eax], dl
40e85d: sub    eax, 0x20c
40e862: mov    byte ptr [esi + eax], dh
40e865: mov    byte ptr [edi + eax], dl
40e868: sub    eax, 0x20c
40e86d: mov    byte ptr [esi + eax], dh
40e870: mov    byte ptr [edi + eax], dl
40e873: sub    eax, 0x20c
40e878: mov    byte ptr [esi + eax], dh
40e87b: mov    byte ptr [edi + eax], dl
40e87e: sub    eax, 0x20c
40e883: mov    byte ptr [esi + eax], dh
40e886: mov    byte ptr [edi + eax], dl
40e889: sub    eax, 0x20c
40e88e: mov    byte ptr [esi + eax], dh
40e891: mov    byte ptr [edi + eax], dl
40e894: sub    eax, 0x20c
40e899: mov    byte ptr [esi + eax], dh
40e89c: mov    byte ptr [edi + eax], dl
40e89f: sub    eax, 0x20c
40e8a4: mov    byte ptr [esi + eax], dh
40e8a7: mov    byte ptr [edi + eax], dl
40e8aa: sub    eax, 0x20c
40e8af: mov    byte ptr [esi + eax], dh
40e8b2: mov    byte ptr [edi + eax], dl
40e8b5: sub    eax, 0x20c
40e8ba: mov    byte ptr [esi + eax], dh
40e8bd: mov    byte ptr [edi + eax], dl
40e8c0: sub    eax, 0x20c
40e8c5: mov    byte ptr [esi + eax], dh
40e8c8: mov    byte ptr [edi + eax], dl
40e8cb: sub    eax, 0x20c
40e8d0: mov    byte ptr [esi + eax], dh
40e8d3: mov    byte ptr [edi + eax], dl
40e8d6: sub    eax, 0x20c
40e8db: mov    byte ptr [esi + eax], dh
40e8de: mov    byte ptr [edi + eax], dl
40e8e1: sub    eax, 0x20c
40e8e6: mov    byte ptr [esi + eax], dh
40e8e9: mov    byte ptr [edi + eax], dl
40e8ec: sub    eax, 0x20c
40e8f1: mov    byte ptr [esi + eax], dh
40e8f4: mov    byte ptr [edi + eax], dl
40e8f7: sub    eax, 0x20c
40e8fc: mov    byte ptr [esi + eax], dh
40e8ff: mov    byte ptr [edi + eax], dl
40e902: sub    eax, 0x20c
40e907: mov    byte ptr [esi + eax], dh
40e90a: mov    byte ptr [edi + eax], dl
40e90d: sub    eax, 0x20c
40e912: mov    byte ptr [esi + eax], dh
40e915: mov    byte ptr [edi + eax], dl
40e918: sub    eax, 0x20c
40e91d: mov    byte ptr [esi + eax], dh
40e920: mov    byte ptr [edi + eax], dl
40e923: sub    eax, 0x20c
40e928: mov    byte ptr [esi + eax], dh
40e92b: mov    byte ptr [edi + eax], dl
40e92e: sub    eax, 0x20c
40e933: mov    byte ptr [esi + eax], dh
40e936: mov    byte ptr [edi + eax], dl
40e939: sub    eax, 0x20c
40e93e: mov    byte ptr [esi + eax], dh
40e941: mov    byte ptr [edi + eax], dl
40e944: sub    eax, 0x20c
40e949: mov    byte ptr [esi + eax], dh
40e94c: mov    byte ptr [edi + eax], dl
40e94f: sub    eax, 0x20c
40e954: mov    byte ptr [esi + eax], dh
40e957: mov    byte ptr [edi + eax], dl
40e95a: sub    eax, 0x20c
40e95f: mov    byte ptr [esi + eax], dh
40e962: mov    byte ptr [edi + eax], dl
40e965: sub    eax, 0x20c
40e96a: mov    byte ptr [esi + eax], dh
40e96d: mov    byte ptr [edi + eax], dl
40e970: sub    eax, 0x20c
40e975: mov    byte ptr [esi + eax], dh
40e978: mov    byte ptr [edi + eax], dl
40e97b: sub    eax, 0x20c
40e980: mov    byte ptr [esi + eax], dh
40e983: mov    byte ptr [edi + eax], dl
40e986: sub    eax, 0x20c
40e98b: mov    byte ptr [esi + eax], dh
40e98e: mov    byte ptr [edi + eax], dl
40e991: sub    eax, 0x20c
40e996: mov    byte ptr [esi + eax], dh
40e999: mov    byte ptr [edi + eax], dl
40e99c: sub    eax, 0x20c
40e9a1: mov    byte ptr [esi + eax], dh
40e9a4: mov    byte ptr [edi + eax], dl
40e9a7: sub    eax, 0x20c
40e9ac: mov    byte ptr [esi + eax], dh
40e9af: mov    byte ptr [edi + eax], dl
40e9b2: sub    eax, 0x20c
40e9b7: mov    byte ptr [esi + eax], dh
40e9ba: mov    byte ptr [edi + eax], dl
40e9bd: sub    eax, 0x20c
40e9c2: mov    byte ptr [esi + eax], dh
40e9c5: mov    byte ptr [edi + eax], dl
40e9c8: sub    eax, 0x20c
40e9cd: mov    byte ptr [esi + eax], dh
40e9d0: mov    byte ptr [edi + eax], dl
40e9d3: sub    eax, 0x20c
40e9d8: mov    byte ptr [esi + eax], dh
40e9db: mov    byte ptr [edi + eax], dl
40e9de: sub    eax, 0x20c
40e9e3: mov    byte ptr [esi + eax], dh
40e9e6: mov    byte ptr [edi + eax], dl
40e9e9: sub    eax, 0x20c
40e9ee: mov    byte ptr [esi + eax], dh
40e9f1: mov    byte ptr [edi + eax], dl
40e9f4: sub    eax, 0x20c
40e9f9: mov    byte ptr [esi + eax], dh
40e9fc: mov    byte ptr [edi + eax], dl
40e9ff: sub    eax, 0x20c
40ea04: mov    byte ptr [esi + eax], dh
40ea07: mov    byte ptr [edi + eax], dl
40ea0a: sub    eax, 0x20c
40ea0f: ret    
