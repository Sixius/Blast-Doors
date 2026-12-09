4145b0: push   ebp
4145b1: mov    ebp, esp
4145b3: push   ebx
4145b4: push   esi
4145b5: push   edi
4145b6: push   eax
4145b7: mov    eax, dword ptr [ebp + 8]
4145ba: cmp    byte ptr [eax + 9], 0
4145be: jne    0x414605
4145c0: cmp    word ptr [eax + 0xc], 0x18
4145c5: jl     0x414605
4145c7: push   esi
4145c8: push   edi
4145c9: push   ebp
4145ca: push   edx
4145cb: push   ecx
4145cc: push   ebx
4145cd: push   eax
4145ce: mov    esi, dword ptr [0x49b994]
4145d4: mov    edi, dword ptr [0x49b990]
4145da: mov    ebp, 0x49b578
4145df: movsx  ebx, byte ptr [eax + 5]
4145e3: movsx  ecx, word ptr [eax + 0xc]
4145e7: neg    ebx
4145e9: add    ebx, ecx
4145eb: movsx  ecx, word ptr [eax + 0xa]
4145ef: add    ebp, ecx
4145f1: add    ebp, ecx
4145f3: movsx  edx, byte ptr [eax + 2]
4145f7: call   dword ptr [edx*4 + 0x4539c8]
4145fe: pop    eax
4145ff: pop    ebx
414600: pop    ecx
414601: pop    edx
414602: pop    ebp
414603: pop    edi
414604: pop    esi
414605: pop    eax
414606: pop    edi
414607: pop    esi
414608: pop    ebx
414609: pop    ebp
41460a: ret    
41460b: nop    
41460c: nop    
41460d: nop    
41460e: nop    
41460f: nop    
414610: mov    ebx, 0x18
414615: mov    dh, byte ptr [eax]
414617: mov    dl, byte ptr [eax + 3]
41461a: mov    eax, ebx
41461c: imul   eax, dword ptr [0x49a920]
414623: add    eax, ecx
414625: movsx  ecx, word ptr [ebp]
414629: cmp    cx, bx
41462c: jle    0x41463c
41462e: mov    word ptr [ebp], bx
414632: sub    cx, bx
414635: push   eax
414636: call   0x4146e0
41463b: pop    eax
41463c: add    ebp, 2
41463f: add    eax, 1
414642: movsx  ecx, word ptr [ebp]
414646: cmp    cx, bx
414649: jle    0x414659
41464b: mov    word ptr [ebp], bx
41464f: sub    cx, bx
414652: push   eax
414653: call   0x4146e0
414658: pop    eax
414659: add    ebp, 2
41465c: sub    ebx, 1
41465f: sub    eax, dword ptr [0x462738]
414665: movsx  ecx, word ptr [ebp]
414669: cmp    cx, bx
41466c: jle    0x41467c
41466e: mov    word ptr [ebp], bx
414672: sub    cx, bx
414675: push   eax
414676: call   0x4146e0
41467b: pop    eax
41467c: add    ebp, 2
41467f: add    eax, 1
414682: movsx  ecx, word ptr [ebp]
414686: cmp    cx, bx
414689: jle    0x414699
41468b: mov    word ptr [ebp], bx
41468f: sub    cx, bx
414692: push   eax
414693: call   0x4146e0
414698: pop    eax
414699: add    ebp, 2
41469c: add    ebx, 1
41469f: add    eax, dword ptr [0x46273c]
4146a5: movsx  ecx, word ptr [ebp]
4146a9: cmp    cx, bx
4146ac: jle    0x4146bc
4146ae: mov    word ptr [ebp], bx
4146b2: sub    cx, bx
4146b5: push   eax
4146b6: call   0x4146e0
4146bb: pop    eax
4146bc: add    ebp, 2
4146bf: add    eax, 1
4146c2: movsx  ecx, word ptr [ebp]
4146c6: cmp    cx, bx
4146c9: jle    0x4146d9
4146cb: mov    word ptr [ebp], bx
4146cf: sub    cx, bx
4146d2: push   eax
4146d3: call   0x4146e0
4146d8: pop    eax
4146d9: ret    
4146da: nop    
4146db: nop    
4146dc: nop    
4146dd: nop    
4146de: nop    
4146df: nop    
4162f0: sub    ebx, 4
4162f3: cmp    ebx, 0x18
4162f6: jge    0x4162fd
4162f8: mov    ebx, 0x18
4162fd: mov    dh, byte ptr [eax]
4162ff: mov    dl, byte ptr [eax + 3]
416302: mov    eax, ebx
416304: imul   eax, dword ptr [0x49a920]
41630b: add    eax, ecx
41630d: movsx  ecx, word ptr [ebp]
416311: cmp    cx, bx
416314: jle    0x416324
416316: mov    word ptr [ebp], bx
41631a: sub    cx, bx
41631d: push   eax
41631e: call   0x4146e0
416323: pop    eax
416324: add    ebp, 2
416327: add    eax, 1
41632a: movsx  ecx, word ptr [ebp]
41632e: cmp    cx, bx
416331: jle    0x416341
416333: mov    word ptr [ebp], bx
416337: sub    cx, bx
41633a: push   eax
41633b: call   0x4146e0
416340: pop    eax
416341: add    ebp, 2
416344: sub    ebx, 1
416347: sub    eax, dword ptr [0x462738]
41634d: movsx  ecx, word ptr [ebp]
416351: cmp    cx, bx
416354: jle    0x416364
416356: mov    word ptr [ebp], bx
41635a: sub    cx, bx
41635d: push   eax
41635e: call   0x4146e0
416363: pop    eax
416364: add    ebp, 2
416367: add    eax, 1
41636a: movsx  ecx, word ptr [ebp]
41636e: cmp    cx, bx
416371: jle    0x416381
416373: mov    word ptr [ebp], bx
416377: sub    cx, bx
41637a: push   eax
41637b: call   0x4146e0
416380: pop    eax
416381: add    ebp, 2
416384: add    ebx, 1
416387: add    eax, dword ptr [0x46273c]
41638d: movsx  ecx, word ptr [ebp]
416391: cmp    cx, bx
416394: jle    0x4163a4
416396: mov    word ptr [ebp], bx
41639a: sub    cx, bx
41639d: push   eax
41639e: call   0x4146e0
4163a3: pop    eax
4163a4: add    ebp, 2
4163a7: add    eax, 1
4163aa: movsx  ecx, word ptr [ebp]
4163ae: cmp    cx, bx
4163b1: jle    0x4163c1
4163b3: mov    word ptr [ebp], bx
4163b7: sub    cx, bx
4163ba: push   eax
4163bb: call   0x4146e0
4163c0: pop    eax
4163c1: ret    
4163c2: nop    
4163c3: nop    
4163c4: nop    
4163c5: nop    
4163c6: nop    
4163c7: nop    
4163c8: nop    
4163c9: nop    
4163ca: nop    
4163cb: nop    
4163cc: nop    
4163cd: nop    
4163ce: nop    
4163cf: nop    
4163d0: sub    ebx, 4
4163d3: cmp    ebx, 0x18
4163d6: jge    0x4163dd
4163d8: mov    ebx, 0x18
4163dd: mov    dh, byte ptr [eax]
4163df: mov    dl, byte ptr [eax + 3]
4163e2: mov    eax, ebx
4163e4: imul   eax, dword ptr [0x49a920]
4163eb: add    eax, ecx
4163ed: movsx  ecx, word ptr [ebp]
4163f1: cmp    cx, bx
4163f4: jle    0x416404
4163f6: mov    word ptr [ebp], bx
4163fa: sub    cx, bx
4163fd: push   eax
4163fe: call   0x4146e0
416403: pop    eax
416404: add    ebp, 2
416407: add    eax, 1
41640a: movsx  ecx, word ptr [ebp]
41640e: cmp    cx, bx
416411: jle    0x416421
416413: mov    word ptr [ebp], bx
416417: sub    cx, bx
41641a: push   eax
41641b: call   0x4146e0
416420: pop    eax
416421: add    ebp, 2
416424: sub    ebx, 1
416427: sub    eax, dword ptr [0x462738]
41642d: movsx  ecx, word ptr [ebp]
416431: cmp    cx, bx
416434: jle    0x416454
416436: mov    word ptr [ebp], bx
41643a: sub    cx, bx
41643d: push   eax
41643e: mov    byte ptr [esi + eax], 0x20
416442: mov    byte ptr [edi + eax], dl
416445: dec    ecx
416446: je     0x416453
416448: add    eax, dword ptr [0x49a920]
41644e: call   0x4146e0
416453: pop    eax
416454: add    ebp, 2
416457: add    eax, 1
41645a: movsx  ecx, word ptr [ebp]
41645e: cmp    cx, bx
416461: jle    0x416481
416463: mov    word ptr [ebp], bx
416467: sub    cx, bx
41646a: push   eax
41646b: mov    byte ptr [esi + eax], 0x20
41646f: mov    byte ptr [edi + eax], dl
416472: dec    ecx
416473: je     0x416480
416475: add    eax, dword ptr [0x49a920]
41647b: call   0x4146e0
416480: pop    eax
416481: add    ebp, 2
416484: add    ebx, 1
416487: add    eax, dword ptr [0x46273c]
41648d: movsx  ecx, word ptr [ebp]
416491: cmp    cx, bx
416494: jle    0x4164a4
416496: mov    word ptr [ebp], bx
41649a: sub    cx, bx
41649d: push   eax
41649e: call   0x4146e0
4164a3: pop    eax
4164a4: add    ebp, 2
4164a7: add    eax, 1
4164aa: movsx  ecx, word ptr [ebp]
4164ae: cmp    cx, bx
4164b1: jle    0x4164c1
4164b3: mov    word ptr [ebp], bx
4164b7: sub    cx, bx
4164ba: push   eax
4164bb: call   0x4146e0
4164c0: pop    eax
4164c1: ret    
4164c2: nop    
4164c3: nop    
4164c4: nop    
4164c5: nop    
4164c6: nop    
4164c7: nop    
4164c8: nop    
4164c9: nop    
4164ca: nop    
4164cb: nop    
4164cc: nop    
4164cd: nop    
4164ce: nop    
4164cf: nop    
4164d0: cmp    ebx, 0x18
4164d3: jge    0x4164db
4164d5: call   0x414610
4164da: ret    
4164db: sub    ebx, 4
4164de: mov    dh, byte ptr [eax]
4164e0: mov    dl, byte ptr [eax + 3]
4164e3: mov    eax, ebx
4164e5: imul   eax, dword ptr [0x49a920]
4164ec: add    eax, ecx
4164ee: push   dx
4164f0: and    dh, 0x1f
4164f3: shr    dh, 1
4164f5: or     dh, 0x60
4164f8: ror    edx, 0x10
4164fb: pop    dx
4164fd: movsx  ecx, word ptr [ebp]
416501: cmp    cx, bx
416504: jle    0x41655c
416506: mov    word ptr [ebp], bx
41650a: sub    cx, bx
41650d: push   eax
41650e: push   edx
41650f: mov    byte ptr [esi + eax], dh
416512: mov    byte ptr [edi + eax], dl
416515: dec    cx
416517: je     0x41655a
416519: add    eax, dword ptr [0x49a920]
41651f: mov    byte ptr [esi + eax], dh
416522: mov    byte ptr [edi + eax], dl
416525: dec    cx
416527: je     0x41655a
416529: ror    edx, 0x10
41652c: add    eax, dword ptr [0x49a920]
416532: mov    byte ptr [esi + eax], dh
416535: mov    byte ptr [edi + eax], dl
416538: dec    cx
41653a: je     0x41655a
41653c: add    eax, dword ptr [0x49a920]
416542: mov    byte ptr [esi + eax], dh
416545: mov    byte ptr [edi + eax], dl
416548: dec    cx
41654a: je     0x41655a
41654c: ror    edx, 0x10
41654f: add    eax, dword ptr [0x49a920]
416555: call   0x4146e0
41655a: pop    edx
41655b: pop    eax
41655c: add    ebp, 2
41655f: add    eax, 1
416562: movsx  ecx, word ptr [ebp]
416566: cmp    cx, bx
416569: jle    0x4165a1
41656b: mov    word ptr [ebp], bx
41656f: sub    cx, bx
416572: push   eax
416573: push   edx
416574: ror    edx, 0x10
416577: mov    byte ptr [esi + eax], dh
41657a: mov    byte ptr [edi + eax], dl
41657d: dec    cx
41657f: je     0x41659f
416581: add    eax, dword ptr [0x49a920]
416587: mov    byte ptr [esi + eax], dh
41658a: mov    byte ptr [edi + eax], dl
41658d: dec    cx
41658f: je     0x41659f
416591: ror    edx, 0x10
416594: add    eax, dword ptr [0x49a920]
41659a: call   0x4146e0
41659f: pop    edx
4165a0: pop    eax
4165a1: add    ebp, 2
4165a4: sub    ebx, 1
4165a7: sub    eax, dword ptr [0x462738]
4165ad: movsx  ecx, word ptr [ebp]
4165b1: cmp    cx, bx
4165b4: jle    0x41661c
4165b6: mov    word ptr [ebp], bx
4165ba: sub    cx, bx
4165bd: push   eax
4165be: push   edx
4165bf: mov    byte ptr [esi + eax], dh
4165c2: mov    byte ptr [edi + eax], dl
4165c5: dec    cx
4165c7: je     0x41661a
4165c9: add    eax, dword ptr [0x49a920]
4165cf: mov    byte ptr [esi + eax], dh
4165d2: mov    byte ptr [edi + eax], dl
4165d5: dec    cx
4165d7: je     0x41661a
4165d9: add    eax, dword ptr [0x49a920]
4165df: mov    byte ptr [esi + eax], dh
4165e2: mov    byte ptr [edi + eax], dl
4165e5: dec    cx
4165e7: je     0x41661a
4165e9: ror    edx, 0x10
4165ec: add    eax, dword ptr [0x49a920]
4165f2: mov    byte ptr [esi + eax], dh
4165f5: mov    byte ptr [edi + eax], dl
4165f8: dec    cx
4165fa: je     0x41661a
4165fc: add    eax, dword ptr [0x49a920]
416602: mov    byte ptr [esi + eax], dh
416605: mov    byte ptr [edi + eax], dl
416608: dec    cx
41660a: je     0x41661a
41660c: ror    edx, 0x10
41660f: add    eax, dword ptr [0x49a920]
416615: call   0x4146e0
41661a: pop    edx
41661b: pop    eax
41661c: add    ebp, 2
41661f: add    eax, 1
416622: movsx  ecx, word ptr [ebp]
416626: cmp    cx, bx
416629: jle    0x416671
41662b: mov    word ptr [ebp], bx
41662f: sub    cx, bx
416632: push   eax
416633: push   edx
416634: mov    byte ptr [esi + eax], dh
416637: mov    byte ptr [edi + eax], dl
41663a: dec    cx
41663c: je     0x41666f
41663e: ror    edx, 0x10
416641: add    eax, dword ptr [0x49a920]
416647: mov    byte ptr [esi + eax], dh
41664a: mov    byte ptr [edi + eax], dl
41664d: dec    cx
41664f: je     0x41666f
416651: add    eax, dword ptr [0x49a920]
416657: mov    byte ptr [esi + eax], dh
41665a: mov    byte ptr [edi + eax], dl
41665d: dec    cx
41665f: je     0x41666f
416661: ror    edx, 0x10
416664: add    eax, dword ptr [0x49a920]
41666a: call   0x4146e0
41666f: pop    edx
416670: pop    eax
416671: add    ebp, 2
416674: add    ebx, 1
416677: add    eax, dword ptr [0x46273c]
41667d: movsx  ecx, word ptr [ebp]
416681: cmp    cx, bx
416684: jle    0x4166dc
416686: mov    word ptr [ebp], bx
41668a: sub    cx, bx
41668d: push   eax
41668e: push   edx
41668f: mov    byte ptr [esi + eax], dh
416692: mov    byte ptr [edi + eax], dl
416695: dec    cx
416697: je     0x4166da
416699: add    eax, dword ptr [0x49a920]
41669f: mov    byte ptr [esi + eax], dh
4166a2: mov    byte ptr [edi + eax], dl
4166a5: dec    cx
4166a7: je     0x4166da
4166a9: ror    edx, 0x10
4166ac: add    eax, dword ptr [0x49a920]
4166b2: mov    byte ptr [esi + eax], dh
4166b5: mov    byte ptr [edi + eax], dl
4166b8: dec    cx
4166ba: je     0x4166da
4166bc: add    eax, dword ptr [0x49a920]
4166c2: mov    byte ptr [esi + eax], dh
4166c5: mov    byte ptr [edi + eax], dl
4166c8: dec    cx
4166ca: je     0x4166da
4166cc: ror    edx, 0x10
4166cf: add    eax, dword ptr [0x49a920]
4166d5: call   0x4146e0
4166da: pop    edx
4166db: pop    eax
4166dc: add    ebp, 2
4166df: add    eax, 1
4166e2: movsx  ecx, word ptr [ebp]
4166e6: cmp    cx, bx
4166e9: jle    0x416721
4166eb: mov    word ptr [ebp], bx
4166ef: sub    cx, bx
4166f2: push   eax
4166f3: push   edx
4166f4: ror    edx, 0x10
4166f7: mov    byte ptr [esi + eax], dh
4166fa: mov    byte ptr [edi + eax], dl
4166fd: dec    cx
4166ff: je     0x41671f
416701: add    eax, dword ptr [0x49a920]
416707: mov    byte ptr [esi + eax], dh
41670a: mov    byte ptr [edi + eax], dl
41670d: dec    cx
41670f: je     0x41671f
416711: ror    edx, 0x10
416714: add    eax, dword ptr [0x49a920]
41671a: call   0x4146e0
41671f: pop    edx
416720: pop    eax
416721: ret    
416722: nop    
416723: nop    
416724: nop    
416725: nop    
416726: nop    
416727: nop    
416728: nop    
416729: nop    
41672a: nop    
41672b: nop    
41672c: nop    
41672d: nop    
41672e: nop    
41672f: nop    
416730: cmp    ebx, 0x18
416733: jge    0x41673b
416735: call   0x414610
41673a: ret    
41673b: movsx  dx, byte ptr [eax + 4]
416740: add    edx, dword ptr [0x49d9fc]
416746: and    dl, 7
416749: add    dl, 0x14
41674c: mov    byte ptr [0x49b998], dl
416752: mov    dh, byte ptr [eax]
416754: mov    dl, byte ptr [eax + 3]
416757: movsx  eax, byte ptr [eax + 8]
41675b: neg    eax
41675d: add    eax, ebx
41675f: cmp    eax, 0x18
416762: jg     0x416769
416764: mov    eax, 0x18
416769: mov    word ptr [0x49b99c], ax
41676f: imul   eax, dword ptr [0x49a920]
416776: add    eax, ecx
416778: mov    dword ptr [0x49b9a0], eax
41677d: mov    eax, ebx
41677f: imul   eax, dword ptr [0x49a920]
416786: add    eax, ecx
416788: movsx  ecx, word ptr [ebp]
41678c: cmp    cx, bx
41678f: jle    0x4167a1
416791: mov    word ptr [ebp], bx
416795: sub    cx, bx
416798: push   eax
416799: call   0x4146e0
41679e: pop    eax
41679f: mov    ecx, ebx
4167a1: cmp    cx, word ptr [0x49b99c]
4167a8: jle    0x4167de
4167aa: xchg   dword ptr [0x49b9a0], eax
4167b0: xchg   word ptr [0x49b99c], bx
4167b7: xchg   byte ptr [0x49b998], dh
4167bd: mov    word ptr [ebp], bx
4167c1: sub    cx, bx
4167c4: push   eax
4167c5: call   0x4146e0
4167ca: pop    eax
4167cb: xchg   dword ptr [0x49b9a0], eax
4167d1: xchg   word ptr [0x49b99c], bx
4167d8: xchg   byte ptr [0x49b998], dh
4167de: add    ebp, 2
4167e1: add    eax, 1
4167e4: add    dword ptr [0x49b9a0], 1
4167eb: movsx  ecx, word ptr [ebp]
4167ef: cmp    cx, bx
4167f2: jle    0x416804
4167f4: mov    word ptr [ebp], bx
4167f8: sub    cx, bx
4167fb: push   eax
4167fc: call   0x4146e0
416801: pop    eax
416802: mov    ecx, ebx
416804: cmp    cx, word ptr [0x49b99c]
41680b: jle    0x416841
41680d: xchg   dword ptr [0x49b9a0], eax
416813: xchg   word ptr [0x49b99c], bx
41681a: xchg   byte ptr [0x49b998], dh
416820: mov    word ptr [ebp], bx
416824: sub    cx, bx
416827: push   eax
416828: call   0x4146e0
41682d: pop    eax
41682e: xchg   dword ptr [0x49b9a0], eax
416834: xchg   word ptr [0x49b99c], bx
41683b: xchg   byte ptr [0x49b998], dh
416841: add    ebp, 2
416844: add    eax, 1
416847: xchg   dword ptr [0x49b9a0], eax
41684d: sub    eax, dword ptr [0x462738]
416853: xchg   dword ptr [0x49b9a0], eax
416859: sub    word ptr [0x49b99c], 1
416861: movsx  ecx, word ptr [ebp]
416865: cmp    cx, bx
416868: jle    0x41687a
41686a: mov    word ptr [ebp], bx
41686e: sub    cx, bx
416871: push   eax
416872: call   0x4146e0
416877: pop    eax
416878: mov    ecx, ebx
41687a: cmp    cx, word ptr [0x49b99c]
416881: jle    0x4168b7
416883: xchg   dword ptr [0x49b9a0], eax
416889: xchg   word ptr [0x49b99c], bx
416890: xchg   byte ptr [0x49b998], dh
416896: mov    word ptr [ebp], bx
41689a: sub    cx, bx
41689d: push   eax
41689e: call   0x4146e0
4168a3: pop    eax
4168a4: xchg   dword ptr [0x49b9a0], eax
4168aa: xchg   word ptr [0x49b99c], bx
4168b1: xchg   byte ptr [0x49b998], dh
4168b7: add    ebp, 2
4168ba: add    eax, 1
4168bd: add    dword ptr [0x49b9a0], 1
4168c4: movsx  ecx, word ptr [ebp]
4168c8: cmp    cx, bx
4168cb: jle    0x4168dd
4168cd: mov    word ptr [ebp], bx
4168d1: sub    cx, bx
4168d4: push   eax
4168d5: call   0x4146e0
4168da: pop    eax
4168db: mov    ecx, ebx
4168dd: cmp    cx, word ptr [0x49b99c]
4168e4: jle    0x41691a
4168e6: xchg   dword ptr [0x49b9a0], eax
4168ec: xchg   word ptr [0x49b99c], bx
4168f3: xchg   byte ptr [0x49b998], dh
4168f9: mov    word ptr [ebp], bx
4168fd: sub    cx, bx
416900: push   eax
416901: call   0x4146e0
416906: pop    eax
416907: xchg   dword ptr [0x49b9a0], eax
41690d: xchg   word ptr [0x49b99c], bx
416914: xchg   byte ptr [0x49b998], dh
41691a: add    ebp, 2
41691d: add    eax, 1
416920: xchg   dword ptr [0x49b9a0], eax
416926: add    eax, dword ptr [0x46273c]
41692c: xchg   dword ptr [0x49b9a0], eax
416932: add    word ptr [0x49b99c], 1
41693a: movsx  ecx, word ptr [ebp]
41693e: cmp    cx, bx
416941: jle    0x416953
416943: mov    word ptr [ebp], bx
416947: sub    cx, bx
41694a: push   eax
41694b: call   0x4146e0
416950: pop    eax
416951: mov    ecx, ebx
416953: cmp    cx, word ptr [0x49b99c]
41695a: jle    0x416990
41695c: xchg   dword ptr [0x49b9a0], eax
416962: xchg   word ptr [0x49b99c], bx
416969: xchg   byte ptr [0x49b998], dh
41696f: mov    word ptr [ebp], bx
416973: sub    cx, bx
416976: push   eax
416977: call   0x4146e0
41697c: pop    eax
41697d: xchg   dword ptr [0x49b9a0], eax
416983: xchg   word ptr [0x49b99c], bx
41698a: xchg   byte ptr [0x49b998], dh
416990: add    ebp, 2
416993: add    eax, 1
416996: add    dword ptr [0x49b9a0], 1
41699d: movsx  ecx, word ptr [ebp]
4169a1: cmp    cx, bx
4169a4: jle    0x4169b6
4169a6: mov    word ptr [ebp], bx
4169aa: sub    cx, bx
4169ad: push   eax
4169ae: call   0x4146e0
4169b3: pop    eax
4169b4: mov    ecx, ebx
4169b6: cmp    cx, word ptr [0x49b99c]
4169bd: jle    0x4169f3
4169bf: xchg   dword ptr [0x49b9a0], eax
4169c5: xchg   word ptr [0x49b99c], bx
4169cc: xchg   byte ptr [0x49b998], dh
4169d2: mov    word ptr [ebp], bx
4169d6: sub    cx, bx
4169d9: push   eax
4169da: call   0x4146e0
4169df: pop    eax
4169e0: xchg   dword ptr [0x49b9a0], eax
4169e6: xchg   word ptr [0x49b99c], bx
4169ed: xchg   byte ptr [0x49b998], dh
4169f3: ret    
4169f4: nop    
4169f5: nop    
4169f6: nop    
4169f7: nop    
4169f8: nop    
4169f9: nop    
4169fa: nop    
4169fb: nop    
4169fc: nop    
4169fd: nop    
4169fe: nop    
4169ff: nop    
416a00: cmp    ebx, 0x18
416a03: jge    0x416a0b
416a05: call   0x414610
416a0a: ret    
416a0b: sub    ebx, 6
416a0e: mov    dh, byte ptr [eax]
416a10: mov    dl, byte ptr [eax + 3]
416a13: mov    eax, ebx
416a15: imul   eax, dword ptr [0x49a920]
416a1c: add    eax, ecx
416a1e: push   dx
416a20: ror    edx, 0x10
416a23: pop    dx
416a25: and    dh, 0x1f
416a28: shr    dh, 2
416a2b: or     dh, 0x40
416a2e: movsx  ecx, word ptr [ebp]
416a32: cmp    cx, bx
416a35: jle    0x416a83
416a37: mov    word ptr [ebp], bx
416a3b: sub    cx, bx
416a3e: push   eax
416a3f: push   edx
416a40: add    dh, 5
416a43: mov    byte ptr [esi + eax], dh
416a46: mov    byte ptr [edi + eax], dl
416a49: dec    cx
416a4b: je     0x416a81
416a4d: sub    dh, 1
416a50: add    eax, dword ptr [0x49a920]
416a56: mov    byte ptr [esi + eax], dh
416a59: mov    byte ptr [edi + eax], dl
416a5c: dec    cx
416a5e: je     0x416a81
416a60: sub    dh, 1
416a63: add    eax, dword ptr [0x49a920]
416a69: mov    byte ptr [esi + eax], dh
416a6c: mov    byte ptr [edi + eax], dl
416a6f: dec    cx
416a71: je     0x416a81
416a73: ror    edx, 0x10
416a76: add    eax, dword ptr [0x49a920]
416a7c: call   0x4146e0
416a81: pop    edx
416a82: pop    eax
416a83: add    ebp, 2
416a86: add    eax, 1
416a89: movsx  ecx, word ptr [ebp]
416a8d: cmp    cx, bx
416a90: jle    0x416af1
416a92: mov    word ptr [ebp], bx
416a96: sub    cx, bx
416a99: push   eax
416a9a: push   edx
416a9b: add    dh, 4
416a9e: mov    byte ptr [esi + eax], dh
416aa1: mov    byte ptr [edi + eax], dl
416aa4: dec    cx
416aa6: je     0x416aef
416aa8: sub    dh, 1
416aab: add    eax, dword ptr [0x49a920]
416ab1: mov    byte ptr [esi + eax], dh
416ab4: mov    byte ptr [edi + eax], dl
416ab7: dec    cx
416ab9: je     0x416aef
416abb: sub    dh, 1
416abe: add    eax, dword ptr [0x49a920]
416ac4: mov    byte ptr [esi + eax], dh
416ac7: mov    byte ptr [edi + eax], dl
416aca: dec    cx
416acc: je     0x416aef
416ace: sub    dh, 1
416ad1: add    eax, dword ptr [0x49a920]
416ad7: mov    byte ptr [esi + eax], dh
416ada: mov    byte ptr [edi + eax], dl
416add: dec    cx
416adf: je     0x416aef
416ae1: ror    edx, 0x10
416ae4: add    eax, dword ptr [0x49a920]
416aea: call   0x4146e0
416aef: pop    edx
416af0: pop    eax
416af1: add    ebp, 2
416af4: sub    ebx, 1
416af7: sub    eax, dword ptr [0x462738]
416afd: movsx  ecx, word ptr [ebp]
416b01: cmp    cx, bx
416b04: jle    0x416b78
416b06: mov    word ptr [ebp], bx
416b0a: sub    cx, bx
416b0d: push   eax
416b0e: push   edx
416b0f: add    dh, 4
416b12: mov    byte ptr [esi + eax], dh
416b15: mov    byte ptr [edi + eax], dl
416b18: dec    cx
416b1a: je     0x416b76
416b1c: sub    dh, 1
416b1f: add    eax, dword ptr [0x49a920]
416b25: mov    byte ptr [esi + eax], dh
416b28: mov    byte ptr [edi + eax], dl
416b2b: dec    cx
416b2d: je     0x416b76
416b2f: sub    dh, 1
416b32: add    eax, dword ptr [0x49a920]
416b38: mov    byte ptr [esi + eax], dh
416b3b: mov    byte ptr [edi + eax], dl
416b3e: dec    cx
416b40: je     0x416b76
416b42: sub    dh, 1
416b45: add    eax, dword ptr [0x49a920]
416b4b: mov    byte ptr [esi + eax], dh
416b4e: mov    byte ptr [edi + eax], dl
416b51: dec    cx
416b53: je     0x416b76
416b55: sub    dh, 1
416b58: add    eax, dword ptr [0x49a920]
416b5e: mov    byte ptr [esi + eax], dh
416b61: mov    byte ptr [edi + eax], dl
416b64: dec    cx
416b66: je     0x416b76
416b68: ror    edx, 0x10
416b6b: add    eax, dword ptr [0x49a920]
416b71: call   0x4146e0
416b76: pop    edx
416b77: pop    eax
416b78: add    ebp, 2
416b7b: add    eax, 1
416b7e: movsx  ecx, word ptr [ebp]
416b82: cmp    cx, bx
416b85: jle    0x416bf6
416b87: mov    word ptr [ebp], bx
416b8b: sub    cx, bx
416b8e: push   eax
416b8f: push   edx
416b90: mov    byte ptr [esi + eax], dh
416b93: mov    byte ptr [edi + eax], dl
416b96: dec    cx
416b98: je     0x416bf4
416b9a: add    dh, 4
416b9d: add    eax, dword ptr [0x49a920]
416ba3: mov    byte ptr [esi + eax], dh
416ba6: mov    byte ptr [edi + eax], dl
416ba9: dec    cx
416bab: je     0x416bf4
416bad: sub    dh, 1
416bb0: add    eax, dword ptr [0x49a920]
416bb6: mov    byte ptr [esi + eax], dh
416bb9: mov    byte ptr [edi + eax], dl
416bbc: dec    cx
416bbe: je     0x416bf4
416bc0: sub    dh, 1
416bc3: add    eax, dword ptr [0x49a920]
416bc9: mov    byte ptr [esi + eax], dh
416bcc: mov    byte ptr [edi + eax], dl
416bcf: dec    cx
416bd1: je     0x416bf4
416bd3: sub    dh, 1
416bd6: add    eax, dword ptr [0x49a920]
416bdc: mov    byte ptr [esi + eax], dh
416bdf: mov    byte ptr [edi + eax], dl
416be2: dec    cx
416be4: je     0x416bf4
416be6: ror    edx, 0x10
416be9: add    eax, dword ptr [0x49a920]
416bef: call   0x4146e0
416bf4: pop    edx
416bf5: pop    eax
416bf6: add    ebp, 2
416bf9: add    ebx, 1
416bfc: add    eax, dword ptr [0x46273c]
416c02: movsx  ecx, word ptr [ebp]
416c06: cmp    cx, bx
416c09: jle    0x416c6a
416c0b: mov    word ptr [ebp], bx
416c0f: sub    cx, bx
416c12: push   eax
416c13: push   edx
416c14: add    dh, 4
416c17: mov    byte ptr [esi + eax], dh
416c1a: mov    byte ptr [edi + eax], dl
416c1d: dec    cx
416c1f: je     0x416c68
416c21: sub    dh, 1
416c24: add    eax, dword ptr [0x49a920]
416c2a: mov    byte ptr [esi + eax], dh
416c2d: mov    byte ptr [edi + eax], dl
416c30: dec    cx
416c32: je     0x416c68
416c34: sub    dh, 1
416c37: add    eax, dword ptr [0x49a920]
416c3d: mov    byte ptr [esi + eax], dh
416c40: mov    byte ptr [edi + eax], dl
416c43: dec    cx
416c45: je     0x416c68
416c47: sub    dh, 1
416c4a: add    eax, dword ptr [0x49a920]
416c50: mov    byte ptr [esi + eax], dh
416c53: mov    byte ptr [edi + eax], dl
416c56: dec    cx
416c58: je     0x416c68
416c5a: ror    edx, 0x10
416c5d: add    eax, dword ptr [0x49a920]
416c63: call   0x4146e0
416c68: pop    edx
416c69: pop    eax
416c6a: add    ebp, 2
416c6d: add    eax, 1
416c70: movsx  ecx, word ptr [ebp]
416c74: cmp    cx, bx
416c77: jle    0x416cc5
416c79: mov    word ptr [ebp], bx
416c7d: sub    cx, bx
416c80: push   eax
416c81: push   edx
416c82: add    dh, 5
416c85: mov    byte ptr [esi + eax], dh
416c88: mov    byte ptr [edi + eax], dl
416c8b: dec    cx
416c8d: je     0x416cc3
416c8f: sub    dh, 1
416c92: add    eax, dword ptr [0x49a920]
416c98: mov    byte ptr [esi + eax], dh
416c9b: mov    byte ptr [edi + eax], dl
416c9e: dec    cx
416ca0: je     0x416cc3
416ca2: sub    dh, 1
416ca5: add    eax, dword ptr [0x49a920]
416cab: mov    byte ptr [esi + eax], dh
416cae: mov    byte ptr [edi + eax], dl
416cb1: dec    cx
416cb3: je     0x416cc3
416cb5: ror    edx, 0x10
416cb8: add    eax, dword ptr [0x49a920]
416cbe: call   0x4146e0
416cc3: pop    edx
416cc4: pop    eax
416cc5: ret    
416cc6: nop    
416cc7: nop    
416cc8: nop    
416cc9: nop    
416cca: nop    
416ccb: nop    
416ccc: nop    
416ccd: nop    
416cce: nop    
416ccf: nop    
416cd0: cmp    ebx, 0x18
416cd3: jge    0x416cdb
416cd5: call   0x414610
416cda: ret    
416cdb: sub    ebx, 4
416cde: mov    dh, byte ptr [eax]
416ce0: mov    dl, byte ptr [eax + 3]
416ce3: mov    eax, ebx
416ce5: imul   eax, dword ptr [0x49a920]
416cec: add    eax, ecx
416cee: push   dx
416cf0: ror    edx, 0x10
416cf3: pop    dx
416cf5: and    dh, 0x1f
416cf8: shr    dh, 2
416cfb: or     dh, 0x40
416cfe: movsx  ecx, word ptr [ebp]
416d02: cmp    cx, bx
416d05: jle    0x416d66
416d07: mov    word ptr [ebp], bx
416d0b: sub    cx, bx
416d0e: push   eax
416d0f: push   edx
416d10: add    dh, 4
416d13: mov    byte ptr [esi + eax], dh
416d16: mov    byte ptr [edi + eax], dl
416d19: dec    cx
416d1b: je     0x416d64
416d1d: sub    dh, 2
416d20: add    eax, dword ptr [0x49a920]
416d26: mov    byte ptr [esi + eax], dh
416d29: mov    byte ptr [edi + eax], dl
416d2c: dec    cx
416d2e: je     0x416d64
416d30: add    dh, 2
416d33: add    eax, dword ptr [0x49a920]
416d39: mov    byte ptr [esi + eax], dh
416d3c: mov    byte ptr [edi + eax], dl
416d3f: dec    cx
416d41: je     0x416d64
416d43: sub    dh, 2
416d46: add    eax, dword ptr [0x49a920]
416d4c: mov    byte ptr [esi + eax], dh
416d4f: mov    byte ptr [edi + eax], dl
416d52: dec    cx
416d54: je     0x416d64
416d56: ror    edx, 0x10
416d59: add    eax, dword ptr [0x49a920]
416d5f: call   0x4146e0
416d64: pop    edx
416d65: pop    eax
416d66: add    ebp, 2
416d69: add    eax, 1
416d6c: movsx  ecx, word ptr [ebp]
416d70: cmp    cx, bx
416d73: jle    0x416dd4
416d75: mov    word ptr [ebp], bx
416d79: sub    cx, bx
416d7c: push   eax
416d7d: push   edx
416d7e: add    dh, 2
416d81: mov    byte ptr [esi + eax], dh
416d84: mov    byte ptr [edi + eax], dl
416d87: dec    cx
416d89: je     0x416dd2
416d8b: add    dh, 2
416d8e: add    eax, dword ptr [0x49a920]
416d94: mov    byte ptr [esi + eax], dh
416d97: mov    byte ptr [edi + eax], dl
416d9a: dec    cx
416d9c: je     0x416dd2
416d9e: sub    dh, 2
416da1: add    eax, dword ptr [0x49a920]
416da7: mov    byte ptr [esi + eax], dh
416daa: mov    byte ptr [edi + eax], dl
416dad: dec    cx
416daf: je     0x416dd2
416db1: add    dh, 2
416db4: add    eax, dword ptr [0x49a920]
416dba: mov    byte ptr [esi + eax], dh
416dbd: mov    byte ptr [edi + eax], dl
416dc0: dec    cx
416dc2: je     0x416dd2
416dc4: ror    edx, 0x10
416dc7: add    eax, dword ptr [0x49a920]
416dcd: call   0x4146e0
416dd2: pop    edx
416dd3: pop    eax
416dd4: add    ebp, 2
416dd7: sub    ebx, 1
416dda: sub    eax, dword ptr [0x462738]
416de0: movsx  ecx, word ptr [ebp]
416de4: cmp    cx, bx
416de7: jle    0x416e5b
416de9: mov    word ptr [ebp], bx
416ded: sub    cx, bx
416df0: push   eax
416df1: push   edx
416df2: add    dh, 2
416df5: mov    byte ptr [esi + eax], dh
416df8: mov    byte ptr [edi + eax], dl
416dfb: dec    cx
416dfd: je     0x416e59
416dff: add    dh, 2
416e02: add    eax, dword ptr [0x49a920]
416e08: mov    byte ptr [esi + eax], dh
416e0b: mov    byte ptr [edi + eax], dl
416e0e: dec    cx
416e10: je     0x416e59
416e12: sub    dh, 2
416e15: add    eax, dword ptr [0x49a920]
416e1b: mov    byte ptr [esi + eax], dh
416e1e: mov    byte ptr [edi + eax], dl
416e21: dec    cx
416e23: je     0x416e59
416e25: add    dh, 2
416e28: add    eax, dword ptr [0x49a920]
416e2e: mov    byte ptr [esi + eax], dh
416e31: mov    byte ptr [edi + eax], dl
416e34: dec    cx
416e36: je     0x416e59
416e38: sub    dh, 2
416e3b: add    eax, dword ptr [0x49a920]
416e41: mov    byte ptr [esi + eax], dh
416e44: mov    byte ptr [edi + eax], dl
416e47: dec    cx
416e49: je     0x416e59
416e4b: ror    edx, 0x10
416e4e: add    eax, dword ptr [0x49a920]
416e54: call   0x4146e0
416e59: pop    edx
416e5a: pop    eax
416e5b: add    ebp, 2
416e5e: add    eax, 1
416e61: movsx  ecx, word ptr [ebp]
416e65: cmp    cx, bx
416e68: jle    0x416edc
416e6a: mov    word ptr [ebp], bx
416e6e: sub    cx, bx
416e71: push   eax
416e72: push   edx
416e73: add    dh, 4
416e76: mov    byte ptr [esi + eax], dh
416e79: mov    byte ptr [edi + eax], dl
416e7c: dec    cx
416e7e: je     0x416eda
416e80: sub    dh, 2
416e83: add    eax, dword ptr [0x49a920]
416e89: mov    byte ptr [esi + eax], dh
416e8c: mov    byte ptr [edi + eax], dl
416e8f: dec    cx
416e91: je     0x416eda
416e93: add    dh, 2
416e96: add    eax, dword ptr [0x49a920]
416e9c: mov    byte ptr [esi + eax], dh
416e9f: mov    byte ptr [edi + eax], dl
416ea2: dec    cx
416ea4: je     0x416eda
416ea6: sub    dh, 2
416ea9: add    eax, dword ptr [0x49a920]
416eaf: mov    byte ptr [esi + eax], dh
416eb2: mov    byte ptr [edi + eax], dl
416eb5: dec    cx
416eb7: je     0x416eda
416eb9: add    dh, 2
416ebc: add    eax, dword ptr [0x49a920]
416ec2: mov    byte ptr [esi + eax], dh
416ec5: mov    byte ptr [edi + eax], dl
416ec8: dec    cx
416eca: je     0x416eda
416ecc: ror    edx, 0x10
416ecf: add    eax, dword ptr [0x49a920]
416ed5: call   0x4146e0
416eda: pop    edx
416edb: pop    eax
416edc: add    ebp, 2
416edf: add    ebx, 1
416ee2: add    eax, dword ptr [0x46273c]
416ee8: movsx  ecx, word ptr [ebp]
416eec: cmp    cx, bx
416eef: jle    0x416f50
416ef1: mov    word ptr [ebp], bx
416ef5: sub    cx, bx
416ef8: push   eax
416ef9: push   edx
416efa: add    dh, 4
416efd: mov    byte ptr [esi + eax], dh
416f00: mov    byte ptr [edi + eax], dl
416f03: dec    cx
416f05: je     0x416f4e
416f07: sub    dh, 2
416f0a: add    eax, dword ptr [0x49a920]
416f10: mov    byte ptr [esi + eax], dh
416f13: mov    byte ptr [edi + eax], dl
416f16: dec    cx
416f18: je     0x416f4e
416f1a: add    dh, 2
416f1d: add    eax, dword ptr [0x49a920]
416f23: mov    byte ptr [esi + eax], dh
416f26: mov    byte ptr [edi + eax], dl
416f29: dec    cx
416f2b: je     0x416f4e
416f2d: sub    dh, 2
416f30: add    eax, dword ptr [0x49a920]
416f36: mov    byte ptr [esi + eax], dh
416f39: mov    byte ptr [edi + eax], dl
416f3c: dec    cx
416f3e: je     0x416f4e
416f40: ror    edx, 0x10
416f43: add    eax, dword ptr [0x49a920]
416f49: call   0x4146e0
416f4e: pop    edx
416f4f: pop    eax
416f50: add    ebp, 2
416f53: add    eax, 1
416f56: movsx  ecx, word ptr [ebp]
416f5a: cmp    cx, bx
416f5d: jle    0x416fbe
416f5f: mov    word ptr [ebp], bx
416f63: sub    cx, bx
416f66: push   eax
416f67: push   edx
416f68: add    dh, 2
416f6b: mov    byte ptr [esi + eax], dh
416f6e: mov    byte ptr [edi + eax], dl
416f71: dec    cx
416f73: je     0x416fbc
416f75: sub    dh, 2
416f78: add    eax, dword ptr [0x49a920]
416f7e: mov    byte ptr [esi + eax], dh
416f81: mov    byte ptr [edi + eax], dl
416f84: dec    cx
416f86: je     0x416fbc
416f88: add    dh, 2
416f8b: add    eax, dword ptr [0x49a920]
416f91: mov    byte ptr [esi + eax], dh
416f94: mov    byte ptr [edi + eax], dl
416f97: dec    cx
416f99: je     0x416fbc
416f9b: sub    dh, 2
416f9e: add    eax, dword ptr [0x49a920]
416fa4: mov    byte ptr [esi + eax], dh
416fa7: mov    byte ptr [edi + eax], dl
416faa: dec    cx
416fac: je     0x416fbc
416fae: ror    edx, 0x10
416fb1: add    eax, dword ptr [0x49a920]
416fb7: call   0x4146e0
416fbc: pop    edx
416fbd: pop    eax
416fbe: ret    
416fbf: nop    
416fc0: cmp    ebx, 0x18
416fc3: jge    0x416fcb
416fc5: call   0x414610
416fca: ret    
416fcb: sub    ebx, 6
416fce: mov    dh, byte ptr [eax]
416fd0: mov    dl, byte ptr [eax + 3]
416fd3: mov    eax, ebx
416fd5: imul   eax, dword ptr [0x49a920]
416fdc: add    eax, ecx
416fde: push   dx
416fe0: ror    edx, 0x10
416fe3: pop    dx
416fe5: and    dh, 0x1f
416fe8: shr    dh, 1
416fea: or     dh, 0x30
416fed: movsx  ecx, word ptr [ebp]
416ff1: cmp    cx, bx
416ff4: jle    0x41704a
416ff6: mov    word ptr [ebp], bx
416ffa: sub    cx, bx
416ffd: push   eax
416ffe: push   edx
416fff: mov    byte ptr [esi + eax], 0x14
417003: mov    byte ptr [edi + eax], dl
417006: dec    cx
417008: je     0x417048
41700a: add    eax, dword ptr [0x49a920]
417010: mov    byte ptr [esi + eax], dh
417013: mov    byte ptr [edi + eax], dl
417016: dec    cx
417018: je     0x417048
41701a: add    eax, dword ptr [0x49a920]
417020: mov    byte ptr [esi + eax], dh
417023: mov    byte ptr [edi + eax], dl
417026: dec    cx
417028: je     0x417048
41702a: add    eax, dword ptr [0x49a920]
417030: mov    byte ptr [esi + eax], dh
417033: mov    byte ptr [edi + eax], dl
417036: dec    cx
417038: je     0x417048
41703a: ror    edx, 0x10
41703d: add    eax, dword ptr [0x49a920]
417043: call   0x4146e0
417048: pop    edx
417049: pop    eax
41704a: add    ebp, 2
41704d: add    eax, 1
417050: movsx  ecx, word ptr [ebp]
417054: cmp    cx, bx
417057: jle    0x4170ad
417059: mov    word ptr [ebp], bx
41705d: sub    cx, bx
417060: push   eax
417061: push   edx
417062: mov    byte ptr [esi + eax], 0x14
417066: mov    byte ptr [edi + eax], dl
417069: dec    cx
41706b: je     0x4170ab
41706d: add    eax, dword ptr [0x49a920]
417073: mov    byte ptr [esi + eax], dh
417076: mov    byte ptr [edi + eax], dl
417079: dec    cx
41707b: je     0x4170ab
41707d: add    eax, dword ptr [0x49a920]
417083: mov    byte ptr [esi + eax], dh
417086: mov    byte ptr [edi + eax], dl
417089: dec    cx
41708b: je     0x4170ab
41708d: add    eax, dword ptr [0x49a920]
417093: mov    byte ptr [esi + eax], dh
417096: mov    byte ptr [edi + eax], dl
417099: dec    cx
41709b: je     0x4170ab
41709d: ror    edx, 0x10
4170a0: add    eax, dword ptr [0x49a920]
4170a6: call   0x4146e0
4170ab: pop    edx
4170ac: pop    eax
4170ad: add    ebp, 2
4170b0: sub    ebx, 1
4170b3: sub    eax, dword ptr [0x462738]
4170b9: movsx  ecx, word ptr [ebp]
4170bd: cmp    cx, bx
4170c0: jle    0x417128
4170c2: mov    word ptr [ebp], bx
4170c6: sub    cx, bx
4170c9: push   eax
4170ca: push   edx
4170cb: mov    byte ptr [esi + eax], 0x14
4170cf: mov    byte ptr [edi + eax], dl
4170d2: dec    cx
4170d4: je     0x417126
4170d6: add    eax, dword ptr [0x49a920]
4170dc: mov    byte ptr [esi + eax], 0x12
4170e0: mov    byte ptr [edi + eax], dl
4170e3: dec    cx
4170e5: je     0x417126
4170e7: add    eax, dword ptr [0x49a920]
4170ed: mov    byte ptr [esi + eax], 0x14
4170f1: mov    byte ptr [edi + eax], dl
4170f4: dec    cx
4170f6: je     0x417126
4170f8: add    eax, dword ptr [0x49a920]
4170fe: mov    byte ptr [esi + eax], dh
417101: mov    byte ptr [edi + eax], dl
417104: dec    cx
417106: je     0x417126
417108: add    eax, dword ptr [0x49a920]
41710e: mov    byte ptr [esi + eax], dh
417111: mov    byte ptr [edi + eax], dl
417114: dec    cx
417116: je     0x417126
417118: ror    edx, 0x10
41711b: add    eax, dword ptr [0x49a920]
417121: call   0x4146e0
417126: pop    edx
417127: pop    eax
417128: add    ebp, 2
41712b: add    eax, 1
41712e: sub    dh, 8
417131: movsx  ecx, word ptr [ebp]
417135: cmp    cx, bx
417138: jle    0x4171a0
41713a: mov    word ptr [ebp], bx
41713e: sub    cx, bx
417141: push   eax
417142: push   edx
417143: mov    byte ptr [esi + eax], 0x14
417147: mov    byte ptr [edi + eax], dl
41714a: dec    cx
41714c: je     0x41719e
41714e: add    eax, dword ptr [0x49a920]
417154: mov    byte ptr [esi + eax], 0x12
417158: mov    byte ptr [edi + eax], dl
41715b: dec    cx
41715d: je     0x41719e
41715f: add    eax, dword ptr [0x49a920]
417165: mov    byte ptr [esi + eax], 0x14
417169: mov    byte ptr [edi + eax], dl
41716c: dec    cx
41716e: je     0x41719e
417170: add    eax, dword ptr [0x49a920]
417176: mov    byte ptr [esi + eax], dh
417179: mov    byte ptr [edi + eax], dl
41717c: dec    cx
41717e: je     0x41719e
417180: add    eax, dword ptr [0x49a920]
417186: mov    byte ptr [esi + eax], dh
417189: mov    byte ptr [edi + eax], dl
41718c: dec    cx
41718e: je     0x41719e
417190: ror    edx, 0x10
417193: add    eax, dword ptr [0x49a920]
417199: call   0x4146e0
41719e: pop    edx
41719f: pop    eax
4171a0: add    ebp, 2
4171a3: add    ebx, 1
4171a6: add    eax, dword ptr [0x46273c]
4171ac: movsx  ecx, word ptr [ebp]
4171b0: cmp    cx, bx
4171b3: jle    0x417209
4171b5: mov    word ptr [ebp], bx
4171b9: sub    cx, bx
4171bc: push   eax
4171bd: push   edx
4171be: mov    byte ptr [esi + eax], 0x14
4171c2: mov    byte ptr [edi + eax], dl
4171c5: dec    cx
4171c7: je     0x417207
4171c9: add    eax, dword ptr [0x49a920]
4171cf: mov    byte ptr [esi + eax], dh
4171d2: mov    byte ptr [edi + eax], dl
4171d5: dec    cx
4171d7: je     0x417207
4171d9: add    eax, dword ptr [0x49a920]
4171df: mov    byte ptr [esi + eax], dh
4171e2: mov    byte ptr [edi + eax], dl
4171e5: dec    cx
4171e7: je     0x417207
4171e9: add    eax, dword ptr [0x49a920]
4171ef: mov    byte ptr [esi + eax], dh
4171f2: mov    byte ptr [edi + eax], dl
4171f5: dec    cx
4171f7: je     0x417207
4171f9: ror    edx, 0x10
4171fc: add    eax, dword ptr [0x49a920]
417202: call   0x4146e0
417207: pop    edx
417208: pop    eax
417209: add    ebp, 2
41720c: add    eax, 1
41720f: movsx  ecx, word ptr [ebp]
417213: cmp    cx, bx
417216: jle    0x41726c
417218: mov    word ptr [ebp], bx
41721c: sub    cx, bx
41721f: push   eax
417220: push   edx
417221: mov    byte ptr [esi + eax], 0x14
417225: mov    byte ptr [edi + eax], dl
417228: dec    cx
41722a: je     0x41726a
41722c: add    eax, dword ptr [0x49a920]
417232: mov    byte ptr [esi + eax], dh
417235: mov    byte ptr [edi + eax], dl
417238: dec    cx
41723a: je     0x41726a
41723c: add    eax, dword ptr [0x49a920]
417242: mov    byte ptr [esi + eax], dh
417245: mov    byte ptr [edi + eax], dl
417248: dec    cx
41724a: je     0x41726a
41724c: add    eax, dword ptr [0x49a920]
417252: mov    byte ptr [esi + eax], dh
417255: mov    byte ptr [edi + eax], dl
417258: dec    cx
41725a: je     0x41726a
41725c: ror    edx, 0x10
41725f: add    eax, dword ptr [0x49a920]
417265: call   0x4146e0
41726a: pop    edx
41726b: pop    eax
41726c: ret    
41726d: nop    
41726e: nop    
41726f: nop    
417270: cmp    ebx, 0x18
417273: jge    0x41727b
417275: call   0x414610
41727a: ret    
41727b: sub    ebx, 5
41727e: mov    dh, byte ptr [eax]
417280: mov    dl, byte ptr [eax + 3]
417283: mov    eax, ebx
417285: imul   eax, dword ptr [0x49a920]
41728c: add    eax, ecx
41728e: push   dx
417290: ror    edx, 0x10
417293: pop    dx
417295: and    dh, 0x1f
417298: shr    dh, 1
41729a: or     dh, 0x20
41729d: movsx  ecx, word ptr [ebp]
4172a1: cmp    cx, bx
4172a4: jle    0x417309
4172a6: mov    word ptr [ebp], bx
4172aa: sub    cx, bx
4172ad: push   eax
4172ae: push   edx
4172af: mov    byte ptr [esi + eax], dh
4172b2: mov    byte ptr [edi + eax], dl
4172b5: dec    cx
4172b7: je     0x417307
4172b9: add    eax, dword ptr [0x49a920]
4172bf: mov    byte ptr [esi + eax], dh
4172c2: mov    byte ptr [edi + eax], dl
4172c5: dec    cx
4172c7: je     0x417307
4172c9: add    eax, dword ptr [0x49a920]
4172cf: mov    byte ptr [esi + eax], dh
4172d2: mov    byte ptr [edi + eax], dl
4172d5: dec    cx
4172d7: je     0x417307
4172d9: add    eax, dword ptr [0x49a920]
4172df: mov    byte ptr [esi + eax], dh
4172e2: mov    byte ptr [edi + eax], dl
4172e5: dec    cx
4172e7: je     0x417307
4172e9: add    eax, dword ptr [0x49a920]
4172ef: mov    byte ptr [esi + eax], dh
4172f2: mov    byte ptr [edi + eax], dl
4172f5: dec    cx
4172f7: je     0x417307
4172f9: ror    edx, 0x10
4172fc: add    eax, dword ptr [0x49a920]
417302: call   0x4146e0
417307: pop    edx
417308: pop    eax
417309: add    ebp, 2
41730c: add    eax, 1
41730f: movsx  ecx, word ptr [ebp]
417313: cmp    cx, bx
417316: jle    0x41737b
417318: mov    word ptr [ebp], bx
41731c: sub    cx, bx
41731f: push   eax
417320: push   edx
417321: mov    byte ptr [esi + eax], dh
417324: mov    byte ptr [edi + eax], dl
417327: dec    cx
417329: je     0x417379
41732b: add    eax, dword ptr [0x49a920]
417331: mov    byte ptr [esi + eax], dh
417334: mov    byte ptr [edi + eax], dl
417337: dec    cx
417339: je     0x417379
41733b: add    eax, dword ptr [0x49a920]
417341: mov    byte ptr [esi + eax], dh
417344: mov    byte ptr [edi + eax], dl
417347: dec    cx
417349: je     0x417379
41734b: add    eax, dword ptr [0x49a920]
417351: mov    byte ptr [esi + eax], dh
417354: mov    byte ptr [edi + eax], dl
417357: dec    cx
417359: je     0x417379
41735b: add    eax, dword ptr [0x49a920]
417361: mov    byte ptr [esi + eax], dh
417364: mov    byte ptr [edi + eax], dl
417367: dec    cx
417369: je     0x417379
41736b: ror    edx, 0x10
41736e: add    eax, dword ptr [0x49a920]
417374: call   0x4146e0
417379: pop    edx
41737a: pop    eax
41737b: add    ebp, 2
41737e: add    eax, 1
417381: movsx  ecx, word ptr [ebp]
417385: cmp    cx, bx
417388: jle    0x4173ed
41738a: mov    word ptr [ebp], bx
41738e: sub    cx, bx
417391: push   eax
417392: push   edx
417393: mov    byte ptr [esi + eax], dh
417396: mov    byte ptr [edi + eax], dl
417399: dec    cx
41739b: je     0x4173eb
41739d: add    eax, dword ptr [0x49a920]
4173a3: mov    byte ptr [esi + eax], dh
4173a6: mov    byte ptr [edi + eax], dl
4173a9: dec    cx
4173ab: je     0x4173eb
4173ad: add    eax, dword ptr [0x49a920]
4173b3: mov    byte ptr [esi + eax], dh
4173b6: mov    byte ptr [edi + eax], dl
4173b9: dec    cx
4173bb: je     0x4173eb
4173bd: add    eax, dword ptr [0x49a920]
4173c3: mov    byte ptr [esi + eax], dh
4173c6: mov    byte ptr [edi + eax], dl
4173c9: dec    cx
4173cb: je     0x4173eb
4173cd: add    eax, dword ptr [0x49a920]
4173d3: mov    byte ptr [esi + eax], dh
4173d6: mov    byte ptr [edi + eax], dl
4173d9: dec    cx
4173db: je     0x4173eb
4173dd: ror    edx, 0x10
4173e0: add    eax, dword ptr [0x49a920]
4173e6: call   0x4146e0
4173eb: pop    edx
4173ec: pop    eax
4173ed: add    ebp, 2
4173f0: add    eax, 1
4173f3: movsx  ecx, word ptr [ebp]
4173f7: cmp    cx, bx
4173fa: jle    0x41745f
4173fc: mov    word ptr [ebp], bx
417400: sub    cx, bx
417403: push   eax
417404: push   edx
417405: mov    byte ptr [esi + eax], dh
417408: mov    byte ptr [edi + eax], dl
41740b: dec    cx
41740d: je     0x41745d
41740f: add    eax, dword ptr [0x49a920]
417415: mov    byte ptr [esi + eax], dh
417418: mov    byte ptr [edi + eax], dl
41741b: dec    cx
41741d: je     0x41745d
41741f: add    eax, dword ptr [0x49a920]
417425: mov    byte ptr [esi + eax], dh
417428: mov    byte ptr [edi + eax], dl
41742b: dec    cx
41742d: je     0x41745d
41742f: add    eax, dword ptr [0x49a920]
417435: mov    byte ptr [esi + eax], dh
417438: mov    byte ptr [edi + eax], dl
41743b: dec    cx
41743d: je     0x41745d
41743f: add    eax, dword ptr [0x49a920]
417445: mov    byte ptr [esi + eax], dh
417448: mov    byte ptr [edi + eax], dl
41744b: dec    cx
41744d: je     0x41745d
41744f: ror    edx, 0x10
417452: add    eax, dword ptr [0x49a920]
417458: call   0x4146e0
41745d: pop    edx
41745e: pop    eax
41745f: add    ebp, 2
417462: add    eax, 1
417465: movsx  ecx, word ptr [ebp]
417469: cmp    cx, bx
41746c: jle    0x4174d1
41746e: mov    word ptr [ebp], bx
417472: sub    cx, bx
417475: push   eax
417476: push   edx
417477: mov    byte ptr [esi + eax], dh
41747a: mov    byte ptr [edi + eax], dl
41747d: dec    cx
41747f: je     0x4174cf
417481: add    eax, dword ptr [0x49a920]
417487: mov    byte ptr [esi + eax], dh
41748a: mov    byte ptr [edi + eax], dl
41748d: dec    cx
41748f: je     0x4174cf
417491: add    eax, dword ptr [0x49a920]
417497: mov    byte ptr [esi + eax], dh
41749a: mov    byte ptr [edi + eax], dl
41749d: dec    cx
41749f: je     0x4174cf
4174a1: add    eax, dword ptr [0x49a920]
4174a7: mov    byte ptr [esi + eax], dh
4174aa: mov    byte ptr [edi + eax], dl
4174ad: dec    cx
4174af: je     0x4174cf
4174b1: add    eax, dword ptr [0x49a920]
4174b7: mov    byte ptr [esi + eax], dh
4174ba: mov    byte ptr [edi + eax], dl
4174bd: dec    cx
4174bf: je     0x4174cf
4174c1: ror    edx, 0x10
4174c4: add    eax, dword ptr [0x49a920]
4174ca: call   0x4146e0
4174cf: pop    edx
4174d0: pop    eax
4174d1: add    ebp, 2
4174d4: add    eax, 1
4174d7: movsx  ecx, word ptr [ebp]
4174db: cmp    cx, bx
4174de: jle    0x417543
4174e0: mov    word ptr [ebp], bx
4174e4: sub    cx, bx
4174e7: push   eax
4174e8: push   edx
4174e9: mov    byte ptr [esi + eax], dh
4174ec: mov    byte ptr [edi + eax], dl
4174ef: dec    cx
4174f1: je     0x417541
4174f3: add    eax, dword ptr [0x49a920]
4174f9: mov    byte ptr [esi + eax], dh
4174fc: mov    byte ptr [edi + eax], dl
4174ff: dec    cx
417501: je     0x417541
417503: add    eax, dword ptr [0x49a920]
417509: mov    byte ptr [esi + eax], dh
41750c: mov    byte ptr [edi + eax], dl
41750f: dec    cx
417511: je     0x417541
417513: add    eax, dword ptr [0x49a920]
417519: mov    byte ptr [esi + eax], dh
41751c: mov    byte ptr [edi + eax], dl
41751f: dec    cx
417521: je     0x417541
417523: add    eax, dword ptr [0x49a920]
417529: mov    byte ptr [esi + eax], dh
41752c: mov    byte ptr [edi + eax], dl
41752f: dec    cx
417531: je     0x417541
417533: ror    edx, 0x10
417536: add    eax, dword ptr [0x49a920]
41753c: call   0x4146e0
417541: pop    edx
417542: pop    eax
417543: ret    
417544: nop    
417545: nop    
417546: nop    
417547: nop    
417548: nop    
417549: nop    
41754a: nop    
41754b: nop    
41754c: nop    
41754d: nop    
41754e: nop    
41754f: nop    
417550: cmp    ebx, 0x18
417553: jge    0x41755b
417555: call   0x414610
41755a: ret    
41755b: sub    ebx, 5
41755e: mov    dh, byte ptr [eax]
417560: mov    dl, byte ptr [eax + 3]
417563: mov    eax, ebx
417565: imul   eax, dword ptr [0x49a920]
41756c: add    eax, ecx
41756e: push   dx
417570: ror    edx, 0x10
417573: pop    dx
417575: and    dh, 0x1f
417578: shr    dh, 1
41757a: or     dh, 0xc0
41757d: movsx  ecx, word ptr [ebp]
417581: cmp    cx, bx
417584: jle    0x4175ec
417586: mov    word ptr [ebp], bx
41758a: sub    cx, bx
41758d: push   eax
41758e: push   edx
41758f: mov    byte ptr [esi + eax], dh
417592: mov    byte ptr [edi + eax], dl
417595: dec    cx
417597: je     0x4175ea
417599: add    eax, dword ptr [0x49a920]
41759f: mov    byte ptr [esi + eax], dh
4175a2: mov    byte ptr [edi + eax], dl
4175a5: dec    cx
4175a7: je     0x4175ea
4175a9: sub    dh, 1
4175ac: add    eax, dword ptr [0x49a920]
4175b2: mov    byte ptr [esi + eax], dh
4175b5: mov    byte ptr [edi + eax], dl
4175b8: dec    cx
4175ba: je     0x4175ea
4175bc: add    eax, dword ptr [0x49a920]
4175c2: mov    byte ptr [esi + eax], dh
4175c5: mov    byte ptr [edi + eax], dl
4175c8: dec    cx
4175ca: je     0x4175ea
4175cc: add    eax, dword ptr [0x49a920]
4175d2: mov    byte ptr [esi + eax], dh
4175d5: mov    byte ptr [edi + eax], dl
4175d8: dec    cx
4175da: je     0x4175ea
4175dc: ror    edx, 0x10
4175df: add    eax, dword ptr [0x49a920]
4175e5: call   0x4146e0
4175ea: pop    edx
4175eb: pop    eax
4175ec: add    ebp, 2
4175ef: add    eax, 1
4175f2: movsx  ecx, word ptr [ebp]
4175f6: cmp    cx, bx
4175f9: jle    0x417664
4175fb: mov    word ptr [ebp], bx
4175ff: sub    cx, bx
417602: push   eax
417603: push   edx
417604: add    dh, 1
417607: mov    byte ptr [esi + eax], dh
41760a: mov    byte ptr [edi + eax], dl
41760d: dec    cx
41760f: je     0x417662
417611: add    eax, dword ptr [0x49a920]
417617: mov    byte ptr [esi + eax], dh
41761a: mov    byte ptr [edi + eax], dl
41761d: dec    cx
41761f: je     0x417662
417621: sub    dh, 1
417624: add    eax, dword ptr [0x49a920]
41762a: mov    byte ptr [esi + eax], dh
41762d: mov    byte ptr [edi + eax], dl
417630: dec    cx
417632: je     0x417662
417634: add    eax, dword ptr [0x49a920]
41763a: mov    byte ptr [esi + eax], dh
41763d: mov    byte ptr [edi + eax], dl
417640: dec    cx
417642: je     0x417662
417644: add    eax, dword ptr [0x49a920]
41764a: mov    byte ptr [esi + eax], dh
41764d: mov    byte ptr [edi + eax], dl
417650: dec    cx
417652: je     0x417662
417654: ror    edx, 0x10
417657: add    eax, dword ptr [0x49a920]
41765d: call   0x4146e0
417662: pop    edx
417663: pop    eax
417664: add    ebp, 2
417667: add    eax, 1
41766a: movsx  ecx, word ptr [ebp]
41766e: cmp    cx, bx
417671: jle    0x4176d9
417673: mov    word ptr [ebp], bx
417677: sub    cx, bx
41767a: push   eax
41767b: push   edx
41767c: mov    byte ptr [esi + eax], dh
41767f: mov    byte ptr [edi + eax], dl
417682: dec    cx
417684: je     0x4176d7
417686: add    eax, dword ptr [0x49a920]
41768c: mov    byte ptr [esi + eax], dh
41768f: mov    byte ptr [edi + eax], dl
417692: dec    cx
417694: je     0x4176d7
417696: sub    dh, 1
417699: add    eax, dword ptr [0x49a920]
41769f: mov    byte ptr [esi + eax], dh
4176a2: mov    byte ptr [edi + eax], dl
4176a5: dec    cx
4176a7: je     0x4176d7
4176a9: add    eax, dword ptr [0x49a920]
4176af: mov    byte ptr [esi + eax], dh
4176b2: mov    byte ptr [edi + eax], dl
4176b5: dec    cx
4176b7: je     0x4176d7
4176b9: add    eax, dword ptr [0x49a920]
4176bf: mov    byte ptr [esi + eax], dh
4176c2: mov    byte ptr [edi + eax], dl
4176c5: dec    cx
4176c7: je     0x4176d7
4176c9: ror    edx, 0x10
4176cc: add    eax, dword ptr [0x49a920]
4176d2: call   0x4146e0
4176d7: pop    edx
4176d8: pop    eax
4176d9: add    ebp, 2
4176dc: add    eax, 1
4176df: movsx  ecx, word ptr [ebp]
4176e3: cmp    cx, bx
4176e6: jle    0x417751
4176e8: mov    word ptr [ebp], bx
4176ec: sub    cx, bx
4176ef: push   eax
4176f0: push   edx
4176f1: add    dh, 1
4176f4: mov    byte ptr [esi + eax], dh
4176f7: mov    byte ptr [edi + eax], dl
4176fa: dec    cx
4176fc: je     0x41774f
4176fe: add    eax, dword ptr [0x49a920]
417704: mov    byte ptr [esi + eax], dh
417707: mov    byte ptr [edi + eax], dl
41770a: dec    cx
41770c: je     0x41774f
41770e: sub    dh, 1
417711: add    eax, dword ptr [0x49a920]
417717: mov    byte ptr [esi + eax], dh
41771a: mov    byte ptr [edi + eax], dl
41771d: dec    cx
41771f: je     0x41774f
417721: add    eax, dword ptr [0x49a920]
417727: mov    byte ptr [esi + eax], dh
41772a: mov    byte ptr [edi + eax], dl
41772d: dec    cx
41772f: je     0x41774f
417731: add    eax, dword ptr [0x49a920]
417737: mov    byte ptr [esi + eax], dh
41773a: mov    byte ptr [edi + eax], dl
41773d: dec    cx
41773f: je     0x41774f
417741: ror    edx, 0x10
417744: add    eax, dword ptr [0x49a920]
41774a: call   0x4146e0
41774f: pop    edx
417750: pop    eax
417751: add    ebp, 2
417754: add    eax, 1
417757: movsx  ecx, word ptr [ebp]
41775b: cmp    cx, bx
41775e: jle    0x4177c6
417760: mov    word ptr [ebp], bx
417764: sub    cx, bx
417767: push   eax
417768: push   edx
417769: mov    byte ptr [esi + eax], dh
41776c: mov    byte ptr [edi + eax], dl
41776f: dec    cx
417771: je     0x4177c4
417773: add    eax, dword ptr [0x49a920]
417779: mov    byte ptr [esi + eax], dh
41777c: mov    byte ptr [edi + eax], dl
41777f: dec    cx
417781: je     0x4177c4
417783: sub    dh, 1
417786: add    eax, dword ptr [0x49a920]
41778c: mov    byte ptr [esi + eax], dh
41778f: mov    byte ptr [edi + eax], dl
417792: dec    cx
417794: je     0x4177c4
417796: add    eax, dword ptr [0x49a920]
41779c: mov    byte ptr [esi + eax], dh
41779f: mov    byte ptr [edi + eax], dl
4177a2: dec    cx
4177a4: je     0x4177c4
4177a6: add    eax, dword ptr [0x49a920]
4177ac: mov    byte ptr [esi + eax], dh
4177af: mov    byte ptr [edi + eax], dl
4177b2: dec    cx
4177b4: je     0x4177c4
4177b6: ror    edx, 0x10
4177b9: add    eax, dword ptr [0x49a920]
4177bf: call   0x4146e0
4177c4: pop    edx
4177c5: pop    eax
4177c6: add    ebp, 2
4177c9: add    eax, 1
4177cc: movsx  ecx, word ptr [ebp]
4177d0: cmp    cx, bx
4177d3: jle    0x41783e
4177d5: mov    word ptr [ebp], bx
4177d9: sub    cx, bx
4177dc: push   eax
4177dd: push   edx
4177de: add    dh, 1
4177e1: mov    byte ptr [esi + eax], dh
4177e4: mov    byte ptr [edi + eax], dl
4177e7: dec    cx
4177e9: je     0x41783c
4177eb: add    eax, dword ptr [0x49a920]
4177f1: mov    byte ptr [esi + eax], dh
4177f4: mov    byte ptr [edi + eax], dl
4177f7: dec    cx
4177f9: je     0x41783c
4177fb: sub    dh, 1
4177fe: add    eax, dword ptr [0x49a920]
417804: mov    byte ptr [esi + eax], dh
417807: mov    byte ptr [edi + eax], dl
41780a: dec    cx
41780c: je     0x41783c
41780e: add    eax, dword ptr [0x49a920]
417814: mov    byte ptr [esi + eax], dh
417817: mov    byte ptr [edi + eax], dl
41781a: dec    cx
41781c: je     0x41783c
41781e: add    eax, dword ptr [0x49a920]
417824: mov    byte ptr [esi + eax], dh
417827: mov    byte ptr [edi + eax], dl
41782a: dec    cx
41782c: je     0x41783c
41782e: ror    edx, 0x10
417831: add    eax, dword ptr [0x49a920]
417837: call   0x4146e0
41783c: pop    edx
41783d: pop    eax
41783e: ret    
41783f: nop    
417840: cmp    ebx, 0x18
417843: jge    0x41784b
417845: call   0x414610
41784a: ret    
41784b: sub    ebx, 5
41784e: mov    dh, byte ptr [eax]
417850: mov    dl, byte ptr [eax + 3]
417853: mov    eax, ebx
417855: imul   eax, dword ptr [0x49a920]
41785c: add    eax, ecx
41785e: push   dx
417860: ror    edx, 0x10
417863: pop    dx
417865: and    dh, 0x1f
417868: shr    dh, 1
41786a: add    dh, 0x64
41786d: movsx  ecx, word ptr [ebp]
417871: cmp    cx, bx
417874: jle    0x4178cc
417876: mov    word ptr [ebp], bx
41787a: sub    cx, bx
41787d: push   eax
41787e: push   edx
41787f: mov    byte ptr [esi + eax], dh
417882: mov    byte ptr [edi + eax], dl
417885: dec    cx
417887: je     0x4178ca
417889: sub    dh, 2
41788c: add    eax, dword ptr [0x49a920]
417892: mov    byte ptr [esi + eax], dh
417895: mov    byte ptr [edi + eax], dl
417898: dec    cx
41789a: je     0x4178ca
41789c: add    eax, dword ptr [0x49a920]
4178a2: mov    byte ptr [esi + eax], dh
4178a5: mov    byte ptr [edi + eax], dl
4178a8: dec    cx
4178aa: je     0x4178ca
4178ac: add    eax, dword ptr [0x49a920]
4178b2: mov    byte ptr [esi + eax], dh
4178b5: mov    byte ptr [edi + eax], dl
4178b8: dec    cx
4178ba: je     0x4178ca
4178bc: ror    edx, 0x10
4178bf: add    eax, dword ptr [0x49a920]
4178c5: call   0x4146e0
4178ca: pop    edx
4178cb: pop    eax
4178cc: add    ebp, 2
4178cf: sub    ebx, 1
4178d2: sub    eax, dword ptr [0x462738]
4178d8: movsx  ecx, word ptr [ebp]
4178dc: cmp    cx, bx
4178df: jle    0x417947
4178e1: mov    word ptr [ebp], bx
4178e5: sub    cx, bx
4178e8: push   eax
4178e9: push   edx
4178ea: mov    byte ptr [esi + eax], dh
4178ed: mov    byte ptr [edi + eax], dl
4178f0: dec    cx
4178f2: je     0x417945
4178f4: sub    dh, 2
4178f7: add    eax, dword ptr [0x49a920]
4178fd: mov    byte ptr [esi + eax], dh
417900: mov    byte ptr [edi + eax], dl
417903: dec    cx
417905: je     0x417945
417907: add    eax, dword ptr [0x49a920]
41790d: mov    byte ptr [esi + eax], dh
417910: mov    byte ptr [edi + eax], dl
417913: dec    cx
417915: je     0x417945
417917: add    eax, dword ptr [0x49a920]
41791d: mov    byte ptr [esi + eax], dh
417920: mov    byte ptr [edi + eax], dl
417923: dec    cx
417925: je     0x417945
417927: add    eax, dword ptr [0x49a920]
41792d: mov    byte ptr [esi + eax], dh
417930: mov    byte ptr [edi + eax], dl
417933: dec    cx
417935: je     0x417945
417937: ror    edx, 0x10
41793a: add    eax, dword ptr [0x49a920]
417940: call   0x4146e0
417945: pop    edx
417946: pop    eax
417947: add    ebp, 2
41794a: add    eax, 1
41794d: movsx  ecx, word ptr [ebp]
417951: cmp    cx, bx
417954: jle    0x4179bc
417956: mov    word ptr [ebp], bx
41795a: sub    cx, bx
41795d: push   eax
41795e: push   edx
41795f: mov    byte ptr [esi + eax], dh
417962: mov    byte ptr [edi + eax], dl
417965: dec    cx
417967: je     0x4179ba
417969: add    eax, dword ptr [0x49a920]
41796f: mov    byte ptr [esi + eax], dh
417972: mov    byte ptr [edi + eax], dl
417975: dec    cx
417977: je     0x4179ba
417979: sub    dh, 2
41797c: add    eax, dword ptr [0x49a920]
417982: mov    byte ptr [esi + eax], dh
417985: mov    byte ptr [edi + eax], dl
417988: dec    cx
41798a: je     0x4179ba
41798c: add    eax, dword ptr [0x49a920]
417992: mov    byte ptr [esi + eax], dh
417995: mov    byte ptr [edi + eax], dl
417998: dec    cx
41799a: je     0x4179ba
41799c: add    eax, dword ptr [0x49a920]
4179a2: mov    byte ptr [esi + eax], dh
4179a5: mov    byte ptr [edi + eax], dl
4179a8: dec    cx
4179aa: je     0x4179ba
4179ac: ror    edx, 0x10
4179af: add    eax, dword ptr [0x49a920]
4179b5: call   0x4146e0
4179ba: pop    edx
4179bb: pop    eax
4179bc: add    ebp, 2
4179bf: add    eax, 1
4179c2: movsx  ecx, word ptr [ebp]
4179c6: cmp    cx, bx
4179c9: jle    0x417a31
4179cb: mov    word ptr [ebp], bx
4179cf: sub    cx, bx
4179d2: push   eax
4179d3: push   edx
4179d4: mov    byte ptr [esi + eax], dh
4179d7: mov    byte ptr [edi + eax], dl
4179da: dec    cx
4179dc: je     0x417a2f
4179de: add    eax, dword ptr [0x49a920]
4179e4: mov    byte ptr [esi + eax], dh
4179e7: mov    byte ptr [edi + eax], dl
4179ea: dec    cx
4179ec: je     0x417a2f
4179ee: sub    dh, 4
4179f1: add    eax, dword ptr [0x49a920]
4179f7: mov    byte ptr [esi + eax], dh
4179fa: mov    byte ptr [edi + eax], dl
4179fd: dec    cx
4179ff: je     0x417a2f
417a01: add    eax, dword ptr [0x49a920]
417a07: mov    byte ptr [esi + eax], dh
417a0a: mov    byte ptr [edi + eax], dl
417a0d: dec    cx
417a0f: je     0x417a2f
417a11: add    eax, dword ptr [0x49a920]
417a17: mov    byte ptr [esi + eax], dh
417a1a: mov    byte ptr [edi + eax], dl
417a1d: dec    cx
417a1f: je     0x417a2f
417a21: ror    edx, 0x10
417a24: add    eax, dword ptr [0x49a920]
417a2a: call   0x4146e0
417a2f: pop    edx
417a30: pop    eax
417a31: add    ebp, 2
417a34: add    eax, 1
417a37: movsx  ecx, word ptr [ebp]
417a3b: cmp    cx, bx
417a3e: jle    0x417aa6
417a40: mov    word ptr [ebp], bx
417a44: sub    cx, bx
417a47: push   eax
417a48: push   edx
417a49: mov    byte ptr [esi + eax], dh
417a4c: mov    byte ptr [edi + eax], dl
417a4f: dec    cx
417a51: je     0x417aa4
417a53: sub    dh, 4
417a56: add    eax, dword ptr [0x49a920]
417a5c: mov    byte ptr [esi + eax], dh
417a5f: mov    byte ptr [edi + eax], dl
417a62: dec    cx
417a64: je     0x417aa4
417a66: add    eax, dword ptr [0x49a920]
417a6c: mov    byte ptr [esi + eax], dh
417a6f: mov    byte ptr [edi + eax], dl
417a72: dec    cx
417a74: je     0x417aa4
417a76: add    eax, dword ptr [0x49a920]
417a7c: mov    byte ptr [esi + eax], dh
417a7f: mov    byte ptr [edi + eax], dl
417a82: dec    cx
417a84: je     0x417aa4
417a86: add    eax, dword ptr [0x49a920]
417a8c: mov    byte ptr [esi + eax], dh
417a8f: mov    byte ptr [edi + eax], dl
417a92: dec    cx
417a94: je     0x417aa4
417a96: ror    edx, 0x10
417a99: add    eax, dword ptr [0x49a920]
417a9f: call   0x4146e0
417aa4: pop    edx
417aa5: pop    eax
417aa6: add    ebp, 2
417aa9: add    ebx, 1
417aac: add    eax, dword ptr [0x46273c]
417ab2: movsx  ecx, word ptr [ebp]
417ab6: cmp    cx, bx
417ab9: jle    0x417b11
417abb: mov    word ptr [ebp], bx
417abf: sub    cx, bx
417ac2: push   eax
417ac3: push   edx
417ac4: mov    byte ptr [esi + eax], dh
417ac7: mov    byte ptr [edi + eax], dl
417aca: dec    cx
417acc: je     0x417b0f
417ace: sub    dh, 4
417ad1: add    eax, dword ptr [0x49a920]
417ad7: mov    byte ptr [esi + eax], dh
417ada: mov    byte ptr [edi + eax], dl
417add: dec    cx
417adf: je     0x417b0f
417ae1: add    eax, dword ptr [0x49a920]
417ae7: mov    byte ptr [esi + eax], dh
417aea: mov    byte ptr [edi + eax], dl
417aed: dec    cx
417aef: je     0x417b0f
417af1: add    eax, dword ptr [0x49a920]
417af7: mov    byte ptr [esi + eax], dh
417afa: mov    byte ptr [edi + eax], dl
417afd: dec    cx
417aff: je     0x417b0f
417b01: ror    edx, 0x10
417b04: add    eax, dword ptr [0x49a920]
417b0a: call   0x4146e0
417b0f: pop    edx
417b10: pop    eax
417b11: ret    
