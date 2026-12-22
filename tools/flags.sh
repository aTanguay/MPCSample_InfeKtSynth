flags="-Icart -DCART_PANEL -Isrc/engine -Ibuild -Impc/wrapper -O2 -ffp-contract=off -DHYB_RV_BITS=32 -DSY_MAX_VOICES=16 -DSY_DELAY_FRAMES=32768 -DSY_UNI_CAP -DNO_ENGINE_CHANGED=1 -DHAS_SONG_POS=1"
src=(src/engine/{synth,sy_voice,sy_tables,sy_fx,sy_waves,sy_dist_tab,sy_arp_tab,sy_hyb_lfow,sy_cln_rv}.c)
host="port.c mpc/wrapper/vst2_wrap.c"
