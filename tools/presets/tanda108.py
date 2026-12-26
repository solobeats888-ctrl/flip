# Tanda nueva de presets de fabrica de FLIPPER (nombres y valores propios).
# (nombre, motores, patron de demo, valores)  - claves sin '@' = prefijo del primer motor
# Todos crudos: sin reverb (macro ESPACIO a 0), sin chorus del Juno, sin efecto del M1, sin resorte del VCS3.
P = []
def add(name, engines, pat, vals): P.append((name, engines, pat, ' '.join(vals.split())))

# ---------------------------------------------------------------- MINIMOOG (KROKO) 0
add("Sub Cloaca", "0", "b808", "osc1_range=0 osc1_wave=0 osc2_range=1 osc2_wave=0 mix2=0.5 mix3=0 cutoff=260 emphasis=0.05 contour=0.15 f_decay=0.3 a_sustain=1 a_release=0.12 drive=0.1 kbd=0.2")
add("Acid Escamoso", "0", "bass", "osc1_range=1 osc1_wave=2 mix2=0 mix3=0 cutoff=300 emphasis=0.8 contour=0.75 f_decay=0.2 f_sustain=0 a_sustain=0.9 a_release=0.06 glide=0.06 drive=0.75 kbd=0.4 mix1=1 @character=0.5")
add("Funk Mandibula", "0", "bass", "osc1_range=1 osc1_wave=3 osc2_range=1 osc2_wave=4 osc2_detune=0.05 mix2=0.6 mix3=0 cutoff=480 emphasis=0.35 contour=0.6 f_decay=0.12 f_sustain=0.1 a_decay=0.25 a_sustain=0.4 a_release=0.08")
add("Lead Colmillo", "0", "lead", "osc1_wave=2 osc2_wave=2 osc2_detune=0.12 osc3_range=3 osc3_wave=3 mix3=0.35 cutoff=2600 emphasis=0.45 contour=0.3 f_attack=0.05 f_decay=0.8 f_sustain=0.6 glide=0.12 drive=0.7")
add("Silbido de Pantano", "0", "lead", "osc1_wave=0 mix2=0 mix3=0 noise=0.08 cutoff=1800 emphasis=0 contour=0.1 a_attack=0.06 a_release=0.25 glide=0.03 kbd=0.6")
add("Quinta Podrida", "0", "lead", "osc2_detune=7 osc3_range=3 osc3_detune=-0.03 mix2=0.75 mix3=0.4 cutoff=1500 emphasis=0.3 contour=0.35 f_decay=0.6 f_sustain=0.5 drive=0.65")
add("Tom Reptil", "0", "perc", "osc1_wave=0 mix2=0 mix3=0 noise=0.3 cutoff=900 emphasis=0.85 kbd=1 contour=0.9 f_decay=0.18 f_sustain=0 a_decay=0.35 a_sustain=0 a_release=0.3 mix1=1 @character=0.45")
add("Oboe del Charco", "0", "lead", "osc1_wave=5 mix2=0 mix3=0 cutoff=1300 emphasis=0.2 contour=0.25 f_attack=0.04 f_decay=0.5 f_sustain=0.7 a_attack=0.04 a_release=0.15 kbd=0.7")
add("Pad Cienaga", "0", "pad", "osc2_detune=0.1 osc3_range=2 osc3_detune=-0.12 mix2=0.8 mix3=0.7 cutoff=900 emphasis=0.15 contour=0.35 f_attack=1.2 f_decay=2 f_sustain=0.5 f_release=1.5 a_attack=0.9 a_release=1.8")
add("Golpe 808 Kroko", "0", "b808", "osc1_range=0 osc1_wave=0 mix2=0 mix3=0 cutoff=180 emphasis=0 contour=0 a_decay=1.4 a_sustain=0 a_release=0.6 drive=0.4 kbd=0")
add("Chirrido Laser", "0", "perc", "osc1_range=4 osc1_wave=3 mix2=0 mix3=0 cutoff=3500 emphasis=0.95 contour=1 f_decay=0.45 f_sustain=0 a_decay=0.5 a_sustain=0 a_release=0.2 glide=0.4 mix1=1 @character=0.45")

# ---------------------------------------------------------------- PROPHET-5 (PROFETA) 1
add("Pad Catedral", "1", "pad", "b_fine=0.1 cutoff=1100 res=0.15 fenv=0.3 f_attack=1.5 f_decay=2 f_sustain=0.6 f_release=2 a_attack=1.2 a_sustain=0.9 a_release=2.5")
add("Cuerdas Sotana", "1", "chord", "a_saw=0 a_pulse=1 a_pw=0.3 b_saw=0 b_pulse=1 b_pw=0.7 b_fine=0.06 lfo_pw=0.25 lfo_rate=5 cutoff=3500 res=0.05 fenv=0.1 kbd=0.7 a_attack=0.45 a_release=1.2")
add("Bajo Diezmo", "1", "bass", "a_pulse=1 b_semi=-12 b_saw=0 b_pulse=1 b_fine=0 pm_oscb=0.3 pm_freqa=0 pm_filter=1 cutoff=380 res=0.35 fenv=0.55 f_decay=0.25 f_sustain=0.1 a_decay=0.4 a_sustain=0.7 a_release=0.1 glide=0.02")
add("Clavi de Pulpito", "1", "keys", "a_saw=0 a_pulse=1 a_pw=0.12 mix_b=0 cutoff=1800 res=0.3 fenv=0.5 f_decay=0.15 f_sustain=0 kbd=1 a_decay=0.45 a_sustain=0 a_release=0.12")
add("Organo de Misa", "1", "chord", "a_saw=0 a_pulse=1 a_pw=0.2 b_semi=19 b_saw=0 b_pulse=1 b_pw=0.2 b_fine=0 mix_b=0.5 cutoff=6000 res=0 fenv=0 a_attack=0.005 a_sustain=1 a_release=0.06")
add("Pluck Hostia", "1", "pluck", "pm_oscb=0.25 pm_freqa=1 b_semi=7 b_saw=0 b_tri=1 cutoff=2500 fenv=0.6 f_decay=0.2 f_sustain=0 a_decay=0.5 a_sustain=0 a_release=0.3 mix_a=1 mix_b=0.8")
add("Arpegio Rosario", "1", "arp", "@arp_on=1 @arp_mode=1 @arp_rate=4 @arp_oct=1 cutoff=1800 res=0.55 fenv=0.65 f_decay=0.15 f_sustain=0.1 a_decay=0.35 a_sustain=0 a_release=0.1 pm_oscb=0.25 pm_freqa=1 b_semi=12")
add("Trueno Celestial", "1", "drone", "mix_a=0 mix_b=0 noise=1 cutoff=600 res=0.6 fenv=0.9 f_attack=1.5 f_decay=2.5 f_sustain=0.2 lfo_filter=0.3 lfo_rate=0.3 a_attack=0.8 a_release=2")
add("Teclas Confesion", "1", "keys", "a_saw=0 a_pulse=1 b_semi=12 b_saw=0 b_tri=1 mix_a=0.3 mix_b=0.8 cutoff=2000 res=0 fenv=0.3 f_decay=0.9 a_decay=1.5 a_sustain=0.2 a_release=0.4")
add("Stab Ofertorio", "1", "keys", "b_fine=0.1 cutoff=500 res=0.2 fenv=0.7 f_attack=0.02 f_decay=0.25 f_sustain=0.2 a_decay=0.3 a_sustain=0.3 a_release=0.15")

# ---------------------------------------------------------------- JUPITER-8 (PITER) 2
add("Bajo Anillo", "2", "bass", "vco1_wave=1 vco1_range=0 cross=0.35 vco2_wave=0 vco2_range=0 vco2_fine=0 cutoff=450 res=0.4 env_amt=0.6 e1_decay=0.2 e1_sustain=0.15 e2_sustain=0.9 e2_release=0.1")
add("Stab Galaxia", "2", "keys", "vco1_wave=1 vco2_wave=1 vco2_fine=0.25 cutoff=2500 res=0.55 env_amt=0.35 e1_decay=0.5 e1_sustain=0.3 e2_decay=0.6 e2_sustain=0.1 e2_release=0.3")
add("Polvo Estelar", "2", "drone", "vco2_wave=3 mix=1 cutoff=2500 res=0.5 lfo_vcf=0.5 lfo_rate=0.25 lfo_wave=0 env_amt=0 e2_attack=1.2 e2_release=2")
add("Lead Cometa", "2", "lead", "vco1_wave=2 pw=0.12 hpf=400 lfo_pwm=0.25 lfo_rate=4 vco2_wave=0 vco2_range=2 vco2_fine=0 mix=0.3 cutoff=6000 res=0.2 env_amt=0.1 e1_decay=0.5 e1_sustain=0.5 e2_attack=0.02")
add("Campana Luna", "2", "bell", "vco1_wave=0 vco2_wave=0 vco2_range=2 vco2_fine=0 cross=0.7 hpf=300 cutoff=6000 env_amt=0.2 e2_decay=1.6 e2_sustain=0 e2_release=1.2")
add("Pad Agujero Negro", "2", "pad", "slope=0 vco1_wave=0 vco2_wave=1 vco2_range=0 vco2_fine=0.15 cutoff=700 res=0.2 env_amt=0.1 e2_attack=1.8 e2_release=3")
add("Pulso Satelite", "2", "pluck", "slope=0 vco1_wave=2 pw=0.15 mix=0 hpf=600 cutoff=1500 res=0.8 env_amt=1 e1_decay=0.06 e1_sustain=0 e2_decay=0.3 e2_sustain=0 e2_release=0.2")
add("Sirena Marciana", "2", "drone", "vco1_wave=3 vco1_range=2 mix=0 lfo_vco=0.6 lfo_rate=3 lfo_wave=1 cutoff=4000 env_amt=0 e2_sustain=1")
add("Arpegio Asteroide", "2", "arp", "@arp_on=1 @arp_mode=3 @arp_rate=3 @arp_oct=2 vco1_wave=2 cutoff=2500 res=0.3 env_amt=0.4 e1_decay=0.1 e1_sustain=0 e2_decay=0.15 e2_sustain=0 e2_release=0.1")
add("Organo Nebulosa", "2", "chord", "vco1_wave=3 vco2_wave=0 vco2_range=2 mix=0.5 cutoff=8000 res=0 env_amt=0 e2_attack=0.002 e2_decay=0.6 e2_sustain=0.45 e2_release=0.08 vco1_range=0 lfo_vco=0.03 lfo_rate=6")

# ---------------------------------------------------------------- JUNO-60/106 (NO JUNA) 3
add("Bajo Goma", "3", "bass", "saw=0 pulse=1 pw=0.25 sub=0.35 cutoff=300 res=0.55 env_amt=0.7 decay=0.18 sustain=0 release=0.08 range=0 @character=0.45")
add("Hoover Wacha", "3", "lead", "saw=1 pulse=1 pwm_src=1 lfo_rate=6 lfo_dco=0.15 range=0 sub=0.7 cutoff=5000 res=0.1 env_amt=0")
add("Teclas Noventa", "3", "keys", "saw=1 pulse=0 sub=0.2 cutoff=1800 env_amt=0.5 decay=1 sustain=0.1 release=0.5 kbd=0.8")
add("Flauta Rosa", "3", "lead", "saw=0 pulse=1 pw=0.5 pwm_src=0 sub=0 noise=0.05 hpf=2 cutoff=1500 res=0.1 env_amt=0 lfo_delay=0.6 lfo_dco=0.12 lfo_rate=5.5 attack=0.08 release=0.3")
add("Organo Gate", "3", "chord", "vca_mode=1 saw=0 pulse=1 pw=0.5 pwm_src=0 sub=0.5 range=2 cutoff=9000 env_amt=0")
add("Hi-Hat de Juna", "3", "perc", "saw=0 pulse=0 sub=0 noise=1 hpf=2 cutoff=12000 res=0.4 env_amt=0 attack=0.001 decay=0.06 sustain=0 release=0.05 @character=0.5")
add("Pad Aire Rosado", "3", "pad", "range=2 pwm_src=1 lfo_rate=0.6 sub=0.2 hpf=1 cutoff=5000 res=0.1 env_amt=0 attack=1.5 release=3")
add("Arpegio Ametralladora", "3", "arp", "@arp_on=1 @arp_mode=0 @arp_rate=5 @arp_oct=2 saw=0 pulse=1 pw=0.4 sub=0.3 cutoff=1400 res=0.5 env_amt=0.5 decay=0.12 sustain=0 release=0.05")
add("Lead Chicle", "3", "lead", "saw=1 pulse=1 pwm_src=0 pw=0.2 sub=0 lfo_delay=0.4 lfo_dco=0.05 lfo_rate=5 cutoff=3000 res=0.35 env_amt=0.3 decay=0.6 sustain=0.6")

# ---------------------------------------------------------------- CS-80 (ILLUMINARY) 4
add("Cuerdas Piramide", "4", "chord", "l1_saw=0.8 l1_pulse=0 l2_feet=2 l2_saw=0.5 l2_pulse=0 l1_lpf=6000 l2_lpf=6000 l1_hpf=200 l1_fenv=0 l2_fenv=0 l1_attack=0.05 l2_attack=0.05 l1_decay=0.8 l2_decay=0.8 l1_sustain=0.5 l2_sustain=0.5 l1_release=0.5 l2_release=0.5 detune=0.12")
add("Campanilla Ritual", "4", "bell", "l1_feet=2 l1_saw=0 l1_pulse=1 l1_pw=0.1 l1_lpf=9000 l1_fenv=0 l1_attack=0.001 l1_decay=1.2 l1_sustain=0 l1_release=1 balance=0 ring_depth=0.7 ring_speed=40")
add("Bajo Iluminado", "4", "bass", "l1_feet=0 l2_feet=0 l1_saw=1 l2_saw=0 l2_pulse=0.8 l2_pw=0.5 l1_lpf=500 l2_lpf=500 l1_res=0.4 l2_res=0.4 l1_fenv=0.6 l2_fenv=0.6 l1_attack=0.001 l2_attack=0.001 l1_decay=0.3 l2_decay=0.3 l1_sustain=0.2 l2_sustain=0.2 l1_release=0.1 l2_release=0.1 detune=0.03")
add("Glissando Templario", "4", "lead", "gliss=1 porta=0.4 l1_feet=2 l1_saw=0 l1_pulse=1 l1_pw=0.5 l1_lpf=2500 l1_res=0.5 balance=0 l2_feet=2 l2_pulse=0.5 l1_attack=0.02 l2_attack=0.02 l1_release=0.3 l2_release=0.3")
add("Clavecin Mason", "4", "keys", "l1_saw=0 l1_pulse=1 l1_pw=0.2 l1_hpf=400 l1_lpf=6000 l2_feet=2 l2_saw=0.6 l2_pulse=0 l2_lpf=7000 l1_attack=0.001 l2_attack=0.001 l1_decay=0.7 l2_decay=0.5 l1_sustain=0 l2_sustain=0 l1_release=0.3 l2_release=0.3 l1_fenv=0 l2_fenv=0")
add("Coro Sectario", "4", "chord", "l1_saw=1 l1_hpf=500 l1_lpf=1200 l1_res=0.5 l2_saw=0 l2_pulse=1 l2_hpf=900 l2_lpf=2000 l2_res=0.5 l1_fenv=0 l2_fenv=0 l1_attack=0.3 l2_attack=0.35 l1_release=1.2 l2_release=1.2")
add("Pulso Profundo", "4", "drone", "l1_feet=0 l1_saw=1 l1_lpf=300 l1_res=0.7 balance=0.15 ring_depth=0.2 ring_speed=0.5 l1_attack=2 l1_sustain=1 l1_release=3 l2_attack=2 l2_release=3")
add("Piano Neblina", "4", "keys", "l1_saw=0 l1_pulse=1 l1_pw=0.5 l1_lpf=2000 l1_fenv=0.5 l1_attack=0.001 l1_decay=2 l1_sustain=0 l2_saw=1 l2_pulse=0 l2_lpf=4000 l2_attack=0.001 l2_decay=1.2 l2_sustain=0 l1_release=0.6 l2_release=0.5")
add("Ojo que Todo lo Ve", "4", "drone", "l1_saw=0.5 l2_saw=0 l2_pulse=0 l2_noise=0.6 l2_hpf=2000 l2_lpf=9000 ring_depth=0.5 ring_speed=0.5 l1_attack=1 l2_attack=1.5 l1_release=3 l2_release=3")
add("Violin Profano", "4", "lead", "l1_saw=1 l1_pulse=0 l1_hpf=400 l1_lpf=3500 l1_res=0.3 l1_fenv=0 l2_saw=0 l2_pulse=0.6 l2_pw=0.2 l2_hpf=300 l2_lpf=4000 l2_fenv=0 detune=0.1 l1_attack=0.25 l2_attack=0.3 l1_sustain=0.9 l2_sustain=0.9 l1_release=0.4 l2_release=0.4")

# ---------------------------------------------------------------- DX7 (TRAP PROD) 5
OFF = lambda ops: ' '.join(f'op{o}_level=0' for o in ops)
add("Organo Plata", "5", "chord", "algorithm=32 feedback=0 op1_coarse=1 op1_level=0.8 op2_coarse=2 op2_level=0.6 op3_coarse=3 op3_level=0.45 op3_detune=0 op4_coarse=4 op4_level=0.35 op5_coarse=6 op5_level=0.25 op6_coarse=8 op6_level=0.2 "
    + ' '.join(f'op{o}_sustain=1 op{o}_decay=1 op{o}_release=0.08' for o in range(1, 7)))
add("Bajo Slap Billete", "5", "bass", "algorithm=5 feedback=0.2 op1_coarse=1 op1_level=0.95 op1_decay=0.6 op1_sustain=0.3 op1_release=0.1 op2_coarse=1 op2_level=0.65 op2_decay=0.15 op2_sustain=0 " + OFF([3, 4, 5, 6]))
add("Gota de Agua", "5", "perc", "algorithm=5 feedback=0 op1_coarse=1 op1_level=1 op1_decay=0.4 op1_sustain=0 op1_release=0.2 op2_coarse=3 op2_level=0.55 op2_decay=0.06 op2_sustain=0 " + OFF([3, 4, 5, 6]))
add("Flauta FM", "5", "lead", "algorithm=5 feedback=0.1 op1_coarse=1 op1_level=0.9 op1_attack=0.06 op1_decay=1 op1_sustain=0.9 op1_release=0.2 op2_coarse=1 op2_level=0.25 op2_attack=0.08 op2_sustain=0.5 " + OFF([3, 4, 5, 6]) + " lfo_pitch=0.05 lfo_rate=5")
add("Clavinet Diamante", "5", "keys", "algorithm=5 feedback=0.3 op1_coarse=1 op1_level=0.9 op1_decay=0.5 op1_sustain=0 op1_release=0.1 op2_coarse=3 op2_level=0.6 op2_decay=0.3 op2_sustain=0.1 op3_coarse=1 op3_level=0.6 op3_decay=0.4 op3_sustain=0 op3_release=0.1 op4_coarse=5 op4_level=0.45 op4_decay=0.2 " + OFF([5, 6]))
add("Pad Cadena de Oro", "5", "pad", "algorithm=5 feedback=0 op1_coarse=1 op1_level=0.8 op1_attack=1 op1_decay=2 op1_sustain=0.8 op1_release=2 op2_coarse=1 op2_detune=-3 op2_level=0.3 op2_attack=1.5 op2_sustain=0.6 op3_coarse=1 op3_detune=4 op3_level=0.7 op3_attack=1 op3_decay=2 op3_sustain=0.8 op3_release=2 op4_coarse=2 op4_level=0.25 op4_attack=2 op4_sustain=0.6 " + OFF([5, 6]))
add("Metal Ruidoso", "5", "perc", "algorithm=1 feedback=0.9 op1_coarse=1 op1_level=0.85 op1_decay=0.35 op1_sustain=0 op1_release=0.2 op2_coarse=7 op2_level=0.7 op2_decay=0.25 op3_coarse=1 op3_level=0.7 op3_decay=0.3 op3_sustain=0 op3_release=0.2 op4_coarse=11 op4_level=0.6 op4_decay=0.2 op5_coarse=13 op5_level=0.5 op5_decay=0.2 op6_coarse=3 op6_level=0.6 op6_decay=0.2")
add("Kalimba Grillz", "5", "pluck", "algorithm=5 feedback=0 op1_coarse=1 op1_level=0.9 op1_decay=0.9 op1_sustain=0 op1_release=0.3 op2_coarse=6 op2_level=0.35 op2_decay=0.08 op2_sustain=0 op3_coarse=3 op3_level=0.5 op3_decay=0.5 op3_sustain=0 op3_release=0.2 op4_coarse=1 op4_level=0.2 op4_decay=0.1 op4_sustain=0 " + OFF([5, 6]))
add("Lead Diente de Oro", "5", "lead", "algorithm=1 feedback=0.85 op1_coarse=1 op1_level=0.9 op1_sustain=0.9 op1_release=0.2 op2_coarse=1 op2_level=0.7 op2_sustain=0.7 op3_coarse=1 op3_level=0.8 op3_sustain=0.9 op3_release=0.2 op4_coarse=1 op4_level=0.5 op4_sustain=0.7 op5_coarse=2 op5_level=0.4 op5_sustain=0.6 op6_coarse=1 op6_level=0.6 op6_sustain=0.8 lfo_pitch=0.04 lfo_rate=5.5")
add("Vibrafono Joya", "5", "bell", "algorithm=5 feedback=0 op1_coarse=1 op1_level=0.85 op1_decay=2.5 op1_sustain=0 op1_release=1 op2_coarse=3 op2_level=0.25 op2_decay=1 op2_sustain=0 op3_coarse=1 op3_level=0.7 op3_decay=2.2 op3_sustain=0 op3_release=1 op4_coarse=4 op4_level=0.3 op4_decay=0.5 " + OFF([5, 6]) + " lfo_amp=0.3 lfo_rate=5")

# ---------------------------------------------------------------- M1 (ARTURITO) 6
add("Piano House Arturito", "6", "keys", "s1_wave=0 s1_level=0.9 s2_wave=2 s2_level=0.3 s2_coarse=12 s2_fine=0 a_decay=1.2 a_sustain=0.2 a_release=0.3")
add("E.Piano Lavado", "6", "keys", "s1_wave=1 s1_level=0.9 s2_level=0 cutoff=1400 lfo_pitch=0.03 lfo_rate=0.5 a_decay=2 a_sustain=0.1 a_release=0.5")
add("Slap Bajo M", "6", "bass", "s1_wave=6 s1_level=0.9 s2_wave=10 s2_level=0.3 s2_fine=0 cutoff=2500 fenv=0.4 f_decay=0.2 f_sustain=0.2 a_decay=0.8 a_sustain=0.4 a_release=0.1")
add("Cuerdas Disco", "6", "chord", "s1_wave=3 s1_level=0.85 s2_wave=3 s2_level=0.5 s2_coarse=12 s2_fine=10 a_attack=0.2 a_sustain=0.9 a_release=0.8")
add("Metales Stab", "6", "keys", "s1_wave=7 s1_level=0.9 s2_level=0 a_decay=0.4 a_sustain=0.3 a_release=0.2 fenv=0.5 f_decay=0.3")
add("Marimba Robot", "6", "pluck", "s1_wave=8 s1_level=0.95 s2_level=0 a_decay=0.8 a_sustain=0 a_release=0.3")
add("Guitarra Nylon M", "6", "pluck", "s1_wave=10 s1_level=0.95 s2_level=0 cutoff=5000 a_decay=1.2 a_sustain=0 a_release=0.4")
add("Pad Cristal Roto", "6", "pad", "s1_wave=5 s1_level=0.4 s1_coarse=12 s2_wave=9 s2_level=0.8 s2_fine=5 cutoff=3500 lfo_filter=0.2 lfo_rate=0.3 a_attack=0.6 a_sustain=0.9 a_release=2")
add("Organo Iglesia Bit", "6", "chord", "s1_wave=2 s1_level=0.8 s1_coarse=-12 s2_wave=2 s2_level=0.5 s2_coarse=7 s2_fine=0 a_attack=0.01 a_sustain=1 a_release=0.15")
add("Coro Fantasma", "6", "chord", "s1_wave=4 s1_level=0.85 s2_wave=4 s2_level=0.5 s2_coarse=12 s2_fine=-20 lfo_pitch=0.05 lfo_rate=4.5 a_attack=0.4 a_sustain=0.9 a_release=1.2")
add("Pluck Lata", "6", "pluck", "s1_wave=10 s1_level=0.8 s2_wave=5 s2_level=0.3 s2_coarse=19 s2_fine=0 cutoff=4000 fenv=0.6 f_decay=0.1 f_sustain=0 a_decay=0.5 a_sustain=0 a_release=0.2")

# ---------------------------------------------------------------- ARP 2600 (CALAVERA) 7
add("808 Calavera", "7", "b808", "vco1_level=0 vco2_wave=3 vco2_level=1 vco2_tune=-12 vco3_level=0 c1_src=1 c1_dst=1 c1_amt=0.4 ar_attack=0.001 ar_release=0.15 cutoff=900 res=0 fenv=0 kbd=1 attack=0.001 decay=1.2 sustain=0 release=0.6")
add("Bombo Oseo", "7", "perc", "vco1_level=0 vco2_wave=3 vco2_level=1 vco2_tune=-24 vco3_level=0 c1_src=1 c1_dst=1 c1_amt=0.6 ar_attack=0.001 ar_release=0.06 cutoff=600 res=0 fenv=0 kbd=0 attack=0.001 decay=0.35 sustain=0 release=0.2")
add("Caja Huesuda", "7", "perc", "vco1_level=0 vco2_wave=2 vco2_level=0.6 vco2_tune=0 noise=1 noise_color=0 filter_mode=1 cutoff=2500 res=0.2 fenv=0 attack=0.001 decay=0.18 sustain=0 release=0.12 @character=0.45")
add("Lead Tibia", "7", "lead", "vco1_wave=0 vco2_wave=4 vco2_pw=0.2 vco2_tune=7 vco2_level=0.5 porta=0.08 cutoff=2500 res=0.3 fenv=0.3 sustain=0.7")
add("Sirena Sepulcral", "7", "drone", "vco1_wave=1 vco2_level=0 vco3_lf=1 vco3_lfrate=0.5 c1_src=3 c1_dst=0 c1_amt=0.5 cutoff=3000 res=0.1 fenv=0 sustain=1 release=0.5")
add("Bajo Pulso Muerto", "7", "bass", "vco1_level=0 vco2_wave=4 vco2_pw=0.1 vco2_level=0.8 vco2_tune=-12 c1_src=0 c1_dst=4 c1_amt=0.6 cutoff=700 res=0.3 fenv=0.4 decay=0.3 sustain=0.5 release=0.1")
add("Percusion Metalica Ritual", "7", "perc", "vco1_wave=1 vco2_wave=2 vco2_tune=13.4 ring=1 vco1_level=0.2 vco2_level=0.2 noise=0.2 filter_mode=2 cutoff=800 res=0.2 fenv=0 decay=0.25 sustain=0 release=0.15")
add("Pad Fosa", "7", "pad", "vco1_wave=0 vco2_wave=0 vco2_tune=0.12 vco2_level=0.7 vco3_wave=0 vco3_tune=-12 vco3_level=0.5 cutoff=800 res=0.2 fenv=0.15 attack=1.2 decay=2 sustain=0.8 release=2.5")
add("Gotas Acidas", "7", "drone", "vco1_wave=1 vco2_level=0 c1_src=2 c1_dst=0 c1_amt=0.5 sh_rate=6 cutoff=3000 res=0.3 fenv=0 sustain=1 release=0.3")
add("Cuerda Pulsada Calavera", "7", "pluck", "vco1_level=0 vco2_level=0 noise=1 kbd=1 cutoff=600 res=0.95 fenv=0.2 attack=0.001 decay=0.25 sustain=0 release=0.25 @character=0.45")

# ---------------------------------------------------------------- VCS3 (EL QUE LA MATA) 8
add("Bajo Maton", "8", "bass", "osc1_saw=0.8 osc1_sine=0.2 osc2_tune=-12 osc2_square=0.5 osc2_tri=0 pin_25=0 pin_55=1 pin_65=0 cutoff=400 res=0.4 env_attack=0.003 env_on=0.05 env_decay=0.3 env_off=0.2 env_filter=0.5 depth_filter=0.5")
add("Laser Matrix", "8", "perc", "osc1_sine=1 osc1_saw=0 osc2_square=0 osc2_tri=0 pin_25=0 pin_52=1 pin_65=0 depth_pitch=0.8 cutoff=5000 env_attack=0.001 env_on=0.01 env_decay=0.25 env_off=0.2")
add("Wobble Asesino", "8", "bass", "osc1_saw=0.7 osc2_square=0.6 osc2_tune=-12 pin_25=1 osc3_rate=3 depth_filter=0.8 res=0.6 cutoff=600 pin_55=0 pin_65=0")
add("Telefono Muerto", "8", "lead", "osc1_sine=1 osc1_saw=0 osc2_tune=7.03 ring=1 pin_40=1 pin_00=0 pin_10=0 pin_25=0 pin_65=0 cutoff=2500 res=0.3")
add("Vibrato Sucio", "8", "lead", "osc1_saw=0 osc1_sine=0 osc2_tune=0 osc2_square=0.9 osc2_pw=0.15 osc2_tri=0 pin_22=1 pin_23=1 osc3_rate=6 depth_pitch=0.15 pin_25=0 pin_65=0 cutoff=900 res=0.65")
add("Sirena Policia", "8", "drone", "osc1_sine=1 osc1_saw=0 osc2_square=0 osc2_tri=0 pin_22=1 osc3_rate=0.6 osc3_tri=1 osc3_square=0 depth_pitch=0.9 pin_25=0 pin_65=0 cutoff=6000")
add("Golpe Metalico", "8", "perc", "ring=1 pin_40=1 pin_00=0 pin_10=0 osc2_tune=13.7 pin_25=0 pin_65=0 env_attack=0.001 env_on=0.001 env_decay=0.3 env_off=0.2 pin_55=1 depth_filter=0.5 cutoff=1500")
add("Drone Joystick", "8", "drone", "joy_x=0.6 joy_y=-0.4 osc3_rate=0.15 depth_pitch=0.1 depth_filter=0.6 res=0.55 cutoff=900 env_attack=1 env_decay=3")
add("Lluvia Acida", "8", "drone", "pin_30=1 pin_00=0 pin_10=0 pin_25=0 pin_65=0 env_trig=1 env_attack=0.001 env_on=0.02 env_decay=0.06 env_off=0.11 pin_55=1 depth_filter=0.8 res=0.9 cutoff=1800")

# ---------------------------------------------------------------- HIBRIDOS
add("Sub con Mordida", "0,7", "bass", "@minimoog_osc1_range=0 @minimoog_osc1_wave=0 @minimoog_mix2=0 @minimoog_mix3=0 @minimoog_cutoff=300 @minimoog_emphasis=0 @minimoog_contour=0.1 @minimoog_a_sustain=1 @minimoog_a_release=0.1 "
    "@arp2600_vco1_wave=1 @arp2600_vco2_level=0 @arp2600_cutoff=1800 @arp2600_res=0.3 @arp2600_fenv=0.6 @arp2600_decay=0.12 @arp2600_sustain=0 @arp2600_release=0.05")
add("Reese del Pantano", "0,3", "bass", "@minimoog_osc1_range=1 @minimoog_osc2_range=1 @minimoog_osc2_detune=0.25 @minimoog_mix3=0 @minimoog_cutoff=700 @minimoog_emphasis=0.2 @minimoog_contour=0.1 @minimoog_drive=0.5 @minimoog_a_sustain=1 "
    "@juno_range=0 @juno_saw=1 @juno_pulse=0 @juno_sub=0.6 @juno_cutoff=900 @juno_env_amt=0 @juno_lfo_dco=0.02 @juno_lfo_rate=0.4")
add("Vidrio y Terciopelo", "2,5", "pad", "@jupiter8_vco1_wave=1 @jupiter8_vco2_wave=1 @jupiter8_vco2_fine=0.15 @jupiter8_cutoff=1400 @jupiter8_env_amt=0.1 @jupiter8_e2_attack=1 @jupiter8_e2_release=2.5 "
    "@dx7_algorithm=5 @dx7_op1_coarse=2 @dx7_op1_level=0.6 @dx7_op1_attack=0.3 @dx7_op1_decay=3 @dx7_op1_sustain=0.3 @dx7_op1_release=2 @dx7_op2_coarse=7 @dx7_op2_level=0.3 @dx7_op2_decay=2 @dx7_op3_level=0 @dx7_op4_level=0 @dx7_op5_level=0 @dx7_op6_level=0")
add("Templo Digital", "4,6", "pad", "@cs80_l1_saw=0.8 @cs80_l2_pulse=0.5 @cs80_l1_attack=0.8 @cs80_l2_attack=1 @cs80_l1_release=2.5 @cs80_l2_release=2.5 @cs80_l1_lpf=2500 "
    "@m1_s1_wave=5 @m1_s1_level=0.4 @m1_s1_coarse=12 @m1_s2_level=0 @m1_a_attack=0.7 @m1_a_release=2")
add("Piano de Barrio", "5,6", "keys", "@m1_s1_wave=0 @m1_s1_level=0.8 @m1_s2_level=0 @m1_a_decay=1.5 @m1_a_sustain=0.2 @m1_a_release=0.4")
add("Cuerdas de Cuero", "1,6", "chord", "@prophet5_cutoff=900 @prophet5_res=0.1 @prophet5_fenv=0.4 @prophet5_f_attack=0.15 @prophet5_f_decay=0.8 @prophet5_f_sustain=0.5 @prophet5_a_attack=0.12 @prophet5_a_release=0.8 "
    "@m1_s1_wave=3 @m1_s1_level=0.8 @m1_s2_level=0 @m1_a_attack=0.3 @m1_a_release=1")
add("Saxo Oxidado", "0,2", "lead", "@minimoog_osc1_wave=4 @minimoog_mix2=0 @minimoog_mix3=0 @minimoog_cutoff=1100 @minimoog_emphasis=0.15 @minimoog_contour=0.4 @minimoog_f_attack=0.06 @minimoog_f_decay=0.4 @minimoog_f_sustain=0.4 @minimoog_a_attack=0.03 @minimoog_glide=0.04 @minimoog_drive=0.3 "
    "@jupiter8_vco1_wave=2 @jupiter8_pw=0.35 @jupiter8_vco2_wave=3 @jupiter8_mix=0.2 @jupiter8_slope=0 @jupiter8_cutoff=1400 @jupiter8_res=0.1 @jupiter8_env_amt=0.2 @jupiter8_lfo_vco=0.04 @jupiter8_lfo_rate=5 @jupiter8_e2_attack=0.04")
add("Pluck Cristal Sucio", "3,5", "pluck", "@juno_saw=0 @juno_pulse=1 @juno_pw=0.3 @juno_sub=0 @juno_cutoff=1200 @juno_res=0.4 @juno_env_amt=0.6 @juno_decay=0.25 @juno_sustain=0 @juno_release=0.15 "
    "@dx7_algorithm=5 @dx7_op1_level=0.8 @dx7_op1_decay=0.7 @dx7_op2_coarse=5 @dx7_op2_level=0.35 @dx7_op2_decay=0.1 @dx7_op3_level=0 @dx7_op4_level=0 @dx7_op5_level=0 @dx7_op6_level=0")
add("Drone del Fin del Mundo", "7,8", "drone", "@arp2600_vco1_wave=0 @arp2600_vco2_tune=-12 @arp2600_vco2_level=0.7 @arp2600_cutoff=500 @arp2600_res=0.4 @arp2600_attack=1.5 @arp2600_sustain=1 @arp2600_release=3 "
    "@vcs3_pin_30=1 @vcs3_pin_00=0 @vcs3_pin_10=0 @vcs3_osc3_rate=0.12 @vcs3_depth_filter=0.9 @vcs3_res=0.7 @vcs3_cutoff=700 @vcs3_env_attack=2 @vcs3_env_decay=4")
add("Organo Embrujado", "2,8", "chord", "@jupiter8_vco1_wave=3 @jupiter8_vco2_wave=0 @jupiter8_vco2_range=2 @jupiter8_cutoff=7000 @jupiter8_env_amt=0 @jupiter8_e2_sustain=1 @jupiter8_e2_release=0.1 "
    "@vcs3_ring=1 @vcs3_pin_40=1 @vcs3_pin_00=0 @vcs3_pin_10=0 @vcs3_osc2_tune=0.07 @vcs3_pin_25=0 @vcs3_pin_65=0 @vcs3_cutoff=3000")
add("Bajo Fantasma", "1,4", "bass", "@prophet5_b_semi=-12 @prophet5_cutoff=420 @prophet5_res=0.3 @prophet5_fenv=0.5 @prophet5_f_decay=0.3 @prophet5_f_sustain=0.1 @prophet5_a_release=0.1 "
    "@cs80_l1_feet=0 @cs80_l1_saw=0 @cs80_l1_pulse=1 @cs80_l1_lpf=250 @cs80_l1_fenv=0 @cs80_l1_attack=0.001 @cs80_l1_release=0.1 @cs80_balance=0")
add("Arpegio Neon", "2,3", "arp", "@arp_on=1 @arp_mode=2 @arp_rate=3 @arp_oct=2 @jupiter8_vco1_wave=1 @jupiter8_cutoff=1600 @jupiter8_res=0.45 @jupiter8_env_amt=0.5 @jupiter8_e1_decay=0.15 @jupiter8_e1_sustain=0 @jupiter8_e2_decay=0.2 @jupiter8_e2_sustain=0 "
    "@juno_range=2 @juno_saw=0 @juno_pulse=1 @juno_cutoff=3000 @juno_decay=0.1 @juno_sustain=0 @juno_release=0.05")
add("Campanas del Ojo", "4,5", "bell", "@cs80_l1_feet=2 @cs80_l1_saw=0 @cs80_l1_pulse=1 @cs80_l1_attack=0.001 @cs80_l1_decay=1.5 @cs80_l1_sustain=0 @cs80_l1_release=1.2 @cs80_balance=0 @cs80_ring_depth=0.4 @cs80_ring_speed=25 "
    "@dx7_algorithm=5 @dx7_op1_coarse=2 @dx7_op1_decay=2.5 @dx7_op1_level=0.7 @dx7_op2_coarse=7 @dx7_op2_level=0.4 @dx7_op2_decay=1.2 @dx7_op3_level=0 @dx7_op4_level=0 @dx7_op5_level=0 @dx7_op6_level=0")
add("Coro de Calaveras", "6,7", "pad", "@m1_s1_wave=4 @m1_s1_level=0.8 @m1_s2_level=0 @m1_a_attack=0.5 @m1_a_release=1.5 "
    "@arp2600_vco1_wave=0 @arp2600_vco2_level=0 @arp2600_c1_src=2 @arp2600_c1_dst=3 @arp2600_c1_amt=0.4 @arp2600_sh_rate=7 @arp2600_res=0.6 @arp2600_cutoff=1200 @arp2600_attack=0.5 @arp2600_sustain=1 @arp2600_release=1.5")
add("Stab Tres Bestias", "0,1,2", "keys", "@minimoog_osc1_range=1 @minimoog_osc2_range=1 @minimoog_mix3=0 @minimoog_cutoff=900 @minimoog_contour=0.6 @minimoog_f_decay=0.25 @minimoog_f_sustain=0.1 @minimoog_a_decay=0.35 @minimoog_a_sustain=0.2 @minimoog_a_release=0.2 "
    "@prophet5_cutoff=800 @prophet5_fenv=0.6 @prophet5_f_decay=0.25 @prophet5_f_sustain=0.1 @prophet5_a_decay=0.35 @prophet5_a_sustain=0.2 @prophet5_a_release=0.2 "
    "@jupiter8_vco1_wave=1 @jupiter8_vco1_range=2 @jupiter8_vco2_wave=1 @jupiter8_vco2_range=3 @jupiter8_cutoff=3000 @jupiter8_env_amt=0.6 @jupiter8_e1_decay=0.25 @jupiter8_e1_sustain=0.1 @jupiter8_e2_decay=0.35 @jupiter8_e2_sustain=0.2 @jupiter8_e2_release=0.2")
add("Lluvia de Monedas", "5,8", "perc", "@dx7_algorithm=5 @dx7_op1_coarse=4 @dx7_op1_level=1 @dx7_op1_decay=0.3 @dx7_op2_coarse=11 @dx7_op2_level=0.5 @dx7_op2_decay=0.1 @dx7_op3_level=0 @dx7_op4_level=0 @dx7_op5_level=0 @dx7_op6_level=0 "
    "@vcs3_pin_30=1 @vcs3_pin_00=0 @vcs3_pin_10=0 @vcs3_pin_25=0 @vcs3_env_trig=1 @vcs3_env_attack=0.001 @vcs3_env_on=0.01 @vcs3_env_decay=0.04 @vcs3_env_off=0.07 @vcs3_cutoff=6000 @vcs3_res=0.5")
add("Bajo Callejero", "3,7", "b808", "@juno_range=0 @juno_saw=0 @juno_pulse=0 @juno_sub=1 @juno_cutoff=350 @juno_env_amt=0 @juno_decay=1 @juno_sustain=0 @juno_release=0.4 "
    "@arp2600_vco1_level=0 @arp2600_vco2_wave=3 @arp2600_vco2_level=1 @arp2600_vco2_tune=-12 @arp2600_c1_src=1 @arp2600_c1_dst=1 @arp2600_c1_amt=0.25 @arp2600_ar_release=0.08 @arp2600_fenv=0 @arp2600_decay=0.9 @arp2600_sustain=0 @arp2600_release=0.4")
add("Pad Mansion", "1,3", "pad", "@prophet5_b_fine=0.15 @prophet5_cutoff=1600 @prophet5_res=0.1 @prophet5_fenv=0.2 @prophet5_a_attack=1.4 @prophet5_a_release=2.5 @prophet5_lfo_pw=0.2 @prophet5_lfo_rate=0.5 "
    "@juno_range=2 @juno_pwm_src=1 @juno_lfo_rate=0.4 @juno_cutoff=4000 @juno_env_amt=0 @juno_attack=1.6 @juno_release=3")
