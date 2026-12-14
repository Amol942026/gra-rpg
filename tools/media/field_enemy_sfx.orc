; Emberfall. Sygnały źródłowe są odtwarzane wyłącznie w obrębie renderu Csound.
sr=48000
ksmps=16
0dbfs=1
nchnls=2
seed 1275529
giSin ftgen 1,0,16384,10,1
giRasp ftgen 2,0,16384,10,1,.75,.49,.35,.32,.28,.22,.21,.17,.14,.12,.10,.08,.07,.07,.06,.05,.035,.02
gaL init 0
gaR init 0

opcode Add,0,ai
 aX,iPan xin
 aL,aR pan2 aX,iPan
 gaL+=aL
 gaR+=aR
endop

; Materiał Stable Audio. Początek w sekundach, prędkość, wzmocnienie i pasmo.
instr 1
 Sfile strget p4
 aL,aR diskin2 Sfile,p6,p5,0
 aL butterhp aL,p8
 aR butterhp aR,p8
 aL butterlp aL,p9
 aR butterlp aR,p9
 iRelease=min(p3*.4,p10)
 aAmp cosseg 0,.002,1,p3-iRelease-.002,1,iRelease,0
 gaL+=tanh(aL*p7)*aAmp*.53
 gaR+=tanh(aR*p7)*aAmp*.53
endin

; Krótki, gasnący rezonans kontaktu i ziarnisty atak.
instr 2
 kPitch expseg p4*1.43,p3*.13,p4,p3*.87,p4*.63
 aWood poscil .65,kPitch,giSin
 aKnock poscil .29,kPitch*1.614,giSin
 aAir rand 1
 aClick butterbp aAir,p6,p6*.8
 aBase butterbp aAir,p4*1.95,p4*1.5
 aBody transeg 0,.002,0,1,p3-.002,-5,0
 aTip transeg 0,.001,0,1,p3-.001,-12,0
 aHit=((aWood+aKnock+aBase*1.7)*aBody+aClick*2.35*aTip)*p5
 Add aHit,p7
endin

; Oddech, świst powietrza, chlupot lub szelest zależnie od pasma i rytmu.
instr 3
 kCenter expseg p4,p3,p5
 aNoise rand 1
 aBand butterbp aNoise,kCenter,kCenter*p8
 aEdge butterbp aNoise,kCenter*1.65,kCenter*.55
 kRoll poscil .35,p9,giSin
 aEnv cosseg 0,p3*p10,1,p3*(1-p10),0
 aRush=(aBand+.32*aEdge)*sqrt(1300/kCenter)*aEnv*(.9+kRoll)*p6
 Add aRush,p7
endin

; Warstwa gardłowa. Zmiana wysokości, nieregularność oddechu i rezonans pyska.
instr 4
 kPitch expseg p4*.82,p3*.19,p4*1.1,p3*.36,p4*.95,p3*.45,p5
 kDrift randi .065,29
 kFlutter poscil .048,p8,giSin
 aRasp poscil 1,kPitch*(1+kDrift+kFlutter),giRasp
 aAir rand 1
 aMix=aRasp*.76+aAir*.36
 aLow reson aMix,p6,p6*.44,1
 aNose reson aMix,p6*2.45,p6*.57,1
 aTop butterbp aAir,2400,1900
 aEnv cosseg 0,p3*.1,1,p3*.31,.81,p3*.59,0
 kBreath randi .19,23
 aVoice=(aLow+.67*aNose+.17*aTop)*p7*aEnv*(.77+kBreath+3*kFlutter)
 Add aVoice,.50
endin

; Rozstrojone składowe dzwonu i odprysków szkła.
instr 5
 aTone poscil 1,p4,giSin
 aBeats poscil .46,p4*1.004,giSin
 aEnv transeg 0,.003,0,1,p3-.003,-5.7,0
 aMetal=(aTone+aBeats)*aEnv*p5
 Add aMetal,p6
endin

instr 99
 aL butterhp gaL,43
 aR butterhp gaR,43
 outs .86*tanh(aL*1.5),.86*tanh(aR*1.5)
 clear gaL,gaR
endin
