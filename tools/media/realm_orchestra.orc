; Emberfall | orkiestra Pięciu Krain. Render wyłącznie do pliku.
sr=48000
ksmps=32
nchnls=2
0dbfs=1
seed 579241
giSin ftgen 1,0,16384,10,1
giBow ftgen 2,0,16384,10,1,.56,.395,.235,.19,.175,.1,.087,.092,.057,.051,.035,.036,.023,.021,.013
giReed ftgen 3,0,16384,10,1,.09,.46,.075,.22,.031,.087,.043,.039,.028,.02
giHorn ftgen 4,0,16384,10,.88,1,.81,.39,.2,.11,.08,.048,.025,.02
giWood ftgen 5,0,16384,10,1,.255,.075,.028,.013,.008
giWire ftgen 6,0,16384,10,.9,.72,.44,.28,.21,.23,.09,.13,.08,.09,.05,.05,.03
gaL init 0
gaR init 0
gaWashL init 0
gaWashR init 0

opcode Stage,0,aii
 aNote,iPan,iRoom xin
 aL,aR pan2 aNote,iPan
 gaL+=aL
 gaR+=aR
 gaWashL+=aL*iRoom
 gaWashR+=aR*iRoom
endop

; p4 = natężenie, p5 = numer MIDI, p6 = panorama, p7 = zróżnicowanie frazy
; 1 smyczki, 2 krótkie pociągnięcie smyczka, 3 rogi
instr 1,2,3
 iHz=cpsmidinn(p5)
 iAtk=min(p3*.32,(p1==2?.019:(p1==3?.115:.26))*(.8+p7*.5))
 iRel=min(p3*.39,(p1==2?.135:.42))
 kEnv cosseg 0,iAtk,1,(p3-iAtk-iRel)*.62,(p1==2?.45:.92),(p3-iAtk-iRel)*.38,.73,iRel,0
 kArc poscil .095, .32+p7*.21,giSin,p7
 kV poscil .0019,4.52+p7,giSin,p7
 kW poscil .0017,5.24-p7*.7,giSin,frac(p7+.33)
 kD poscil .0012,.65+p7*.51,giSin
 iTab=(p1==3?giHorn:giBow)
 aOne poscil .45,iHz*(1+kV+kD-.0037),iTab,p7
 aTwo poscil .40,iHz*(1+kW-kD+.0032),iTab,frac(p7*.83+.42)
 aThree poscil .36,iHz*(1-kV-kW*.45),iTab,.76
 aFour poscil .29,iHz*(1+kW*.4-.0065),iTab,.24
 aAir rand 1
 aBow butterbp aAir,1670,1300
 iCut=(p1==3?6.7:(p1==2?10:7.8))
 kCut=min(5800,370+iHz*iCut*(kEnv+kArc))
 aBody tone aOne+aTwo+aThree+aFour,kCut
 aBody butterlp aBody,kCut*1.35
 aBody=(aBody+.049*aBow)*kEnv*(1+kArc)*p4
 Stage aBody,p6,.41
endin

; 4 harfa, 5 podwójny strój lutni. Jaśniejsze składowe gasną najszybciej.
instr 4,5
 iHz=cpsmidinn(p5)
 iPair=(p1==5?1:0)
 kAmp transeg 0,.003,1,1,p3*.58,-3.3,.07,p3*.42,-3,0
 kTip expseg 1,.09,.25,p3-.09,.0001
 kBend expseg 1+.002+iPair*.009,.046,1,p3-.046,1
 aRoot poscil .68,iHz*kBend,giSin
 aTwo poscil .31,iHz*2.002,giSin,p7
 aPair poscil .33,iHz*(1.001+iPair*.004)*kBend,giWire,.1
 aWire poscil .36,iHz*(1-.002*iPair),giWire,.43
 aWood poscil .25,iHz*3.007,giSin
 aHigh poscil .15,iHz*5.019,giSin
 aPick rand 1
 aClick butterbp aPick,2630+p7*860,1800
 aOut=aRoot+aTwo+aWood*(.26+kTip)+aHigh*kTip+(aWire+aPair)*(.23+.81*iPair+kTip)
 aOut tone aOut,1050+iPair*790+kTip*5400
 aOut=(aOut+.25*kTip*aClick)*p4*kAmp
 Stage aOut,p6,.38
endin

; 6 flet drewniany, 7 stroik z przedęciem
instr 6,7
 iAtk=min(p3*.22,.068)
 iRel=min(p3*.34,.16)
 kEnv cosseg 0,iAtk,1,p3-iAtk-iRel,.83,iRel,0
 kVEnv linseg 0,p3*.32,1,p3*.68,.66
 kVibr poscil .0046,4.75+p7*.67,giSin,p7
 kBend linseg (p1==7?.975:.988),iAtk*1.32,1,p3-iAtk*1.32,.998
 kBody poscil .047,2.4+p7,giSin
 kHz=cpsmidinn(p5)*kBend*(1+kVEnv*kVibr)
 aBreath rand 1
 aKey butterbp aBreath,1550+p7*580,1900
 aWind butterbp aBreath,kHz,100
 iTab=(p1==6?giWood:giReed)
 aTone poscil 1,kHz,iTab
 aPipe poscil .066,kHz*2.001,giSin
 aTone tone aTone+aPipe,800+kEnv*2400
 aNote=(aTone+.13*aKey+.9*aWind)*p4*kEnv*(1+kBody)
 Stage aNote,p6,.57
endin

; 8 dzwon z wyraźnym tonem uderzeniowym, 9 lodowe płytki
instr 8,9
 iHz=cpsmidinn(p5)
 iBell=(p1==8?1:0)
 kSlow transeg 0,.006,1,1,p3-.006,-4,0
 kQuick transeg 0,.003,1,1,p3-.003,-10,0
 aOne poscil .79,iHz,giSin
 aTwo poscil .26,iHz*1.003,giSin
 aThree poscil .39,iHz*(2.014+iBell*.38),giSin
 aFour poscil .29,iHz*(3.97-iBell*.95),giSin
 aHum poscil .58,iHz*.501,giSin
 aRing poscil .16,iHz*(5.14+iBell*.29),giSin
 aTongue poscil .13,iHz*6.79,giSin
 aMetal=((aOne+aTwo+iBell*aHum)*kSlow+(aThree+aFour+aRing+aTongue)*kQuick)*p4
 Stage aMetal,p6,.78
endin

; 10 chór na samogłosce o, delikatna zmiana formantów na końcu nuty
instr 10
 iHz=cpsmidinn(p5)
 iAtk=min(.65,p3*.32)
 iRel=min(.92,p3*.35)
 kEnv cosseg 0,iAtk,.86,(p3-iAtk-iRel)*.45,1,(p3-iAtk-iRel)*.55,.76,iRel,0
 kAir poscil .003,4.69+p7,giSin,p7
 kWaver poscil .004,5.16-p7,giSin
 aA poscil .4,iHz*(.994+kAir),giBow,.04
 aB poscil .44,iHz*(1.004+kWaver),giBow,.46
 aC poscil .35,iHz*(1-kAir*.6-kWaver*.44),giBow,p7
 aCh=aA+aB+aC
 aF1 reson aCh,460+82*kEnv,168,1
 aF2 reson aCh,970-84*kEnv,217,1
 aF3 reson aCh,2590,300,1
 aVox=(.39*aCh+1.1*aF1+.77*aF2+.26*aF3)*p4*kEnv
 Stage aVox,p6,.73
endin

; 11 bęben obręczowy, 12 wysoki brzeg, 13 wielki bęben
instr 11,12,13
 iHz=cpsmidinn(p5)
 kTension expseg 1.65,.018,1.14,.11,1,p3-.128,.92
 kSkin transeg 0,.002,0,1,p3-.002,-5.7,0
 kBrush transeg 0,.001,0,1,.046,-4,.16,p3-.047,-9,0
 aSkin poscil .85,iHz*kTension,giSin
 aMid poscil .46,iHz*1.593*kTension,giSin
 aRim poscil .32,iHz*2.146*kTension,giSin
 aBuzz rand 1
 aSlap butterbp aBuzz,(p1==12?2260:920),1400
 aBody butterbp aBuzz,250,178
 aDrum=((aSkin+aMid+.65*aBody)*kSkin+(aSlap*1.45+aRim)*kBrush)*p4
 Stage aDrum,p6,(p1==13?.43:.19)
endin

; 14 detal terenu z osobnego źródła, odniesienie do pliku w partyturze
instr 14
 aA,aB diskin2 "detail.wav",p5,0,0
 aMono tone (aA+aB)*.5,7500
 aMid butterhp aMono,170
 kEnv linseg 0,.002,1,p3-.07,1,.068,0
 aMid=aMid*p4*kEnv
 Stage aMid,p6,.50
endin

; 20 środkowy przebieg partii LMMS z zachowaniem obu ogonów
instr 20
 aL,aR diskin2 "lmms.wav",1,p5,0
 gaL+=aL*p4
 gaR+=aR*p4
 gaWashL+=aL*p4*.52
 gaWashR+=aR*p4*.52
endin

; 99 wspólna przestrzeń. Odbicia wczesne i późny pogłos liczone także przed szwem.
instr 99
 aEarlyL delay gaWashR,.029
 aEarlyR delay gaWashL,.041
 aLateL,aLateR reverbsc gaWashL+gaWashR*.26,gaWashR+gaWashL*.26,p4,p5,sr,.6
 aLowL butterhp aLateL,154
 aLowR butterhp aLateR,154
 aL butterhp gaL+aEarlyL*.39+aLowL*1.37,36
 aR butterhp gaR+aEarlyR*.39+aLowR*1.37,36
 outs aL,aR
 clear gaL,gaR,gaWashL,gaWashR
endin
