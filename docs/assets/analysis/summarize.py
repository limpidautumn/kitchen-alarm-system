import sys, os, collections, json
sys.path.insert(0,'analysis')
import extract as E
from elftools.elf.elffile import ELFFile

ROOT=E.ROOT

# ---- source module mapping (header/code origin) ----
def cat_file(p):
    p=p.replace('\\','/')
    # normalize known sources
    p=p.replace('build/Release-g3/','')
    if p.startswith('Drivers/STM32F0xx_HAL_Driver/') or p.startswith('Drivers/CMSIS/'):
        return 'HAL'
    if p.startswith('u8g2/'):
        return 'u8g2'
    if p.startswith('etl/'):
        return 'ETL'
    if p.startswith('newlib/') or p in ('init.c','memset.c','memcpy.c'):
        return 'Startup & runtime'
    if p.startswith('Core/Inc/') or p.startswith('Core/Src/') or p.startswith('Core/Font/') or p.startswith('Core/Music/'):
        base=os.path.basename(p)
        if base in ('ui.cpp','ui.hpp','xbm.hpp','font.hpp'):
            return 'UI'
        if base in ('devices.cpp','devices.hpp','input.hpp','output.hpp','pwm.hpp','pwm_config_calc.hpp','timeout_checker.hpp','time_base.hpp','music_player.hpp','smooth.hpp','serial_tick.hpp') or p.startswith('Core/Music/'):
            return 'Devices & music'
        if base in ('i2c1.cpp','i2c_bus.hpp','ssd1306.hpp'):
            return 'Display & I2C'
        if base in ('system_stm32f0xx.c',):
            return 'Startup & runtime'
        if base in ('gpio.c','i2c.c','tim.c','dma.c','iwdg.c','main.c','stm32f0xx_it.c','stm32f0xx_hal_msp.c'):
            return 'Board & app init'
        if base in ('main.cpp','error.hpp','iwdg.hpp','interrupt_guard.hpp','main.hpp'):
            return 'Board & app init'
        return 'Other'
    return 'Other'

def cat_symbol(name, sec):
    d=name
    if sec=='.rodata':
        if 'u8g2_font_7x13_ui' in d:
            return 'UI'
        if d.startswith('u8g2') or d.startswith('u8x8'):
            return 'u8g2'
        if 'MusicPlayer' in d or 'MidiUpTheHill' in d:
            return 'Devices & music'
        if 'AHBPrescTable' in d or 'PLLMULFactorTable' in d or 'PredivFactorTable' in d:
            return 'HAL'
        if 'app::ui' in d or 'CSWTCH' in d:
            return 'UI'
        return 'Other'
    if sec=='.data':
        if d in ('completed.1','object.0') or 'SystemCoreClock' in d:
            return 'Startup & runtime'
        if 'icon_' in d or 'contact_mode_dirty' in d:
            return 'UI'
        if 'DebouncedDigitalInput' in d or 'IncrementalEncoderInput' in d or 'app::devices' in d:
            return 'Devices & music'
        if 'app::Ssd1306' in d or 'app::i2c1' in d:
            return 'Display & I2C'
        if 'app::ui' in d:
            return 'UI'
        return 'Other'
    if sec=='.bss':
        if d in ('completed.1','object.0'):
            return 'Startup & runtime'
        if 'in_transfer' in d or d.startswith('buf.'):
            return 'u8g2'
        if 'DebouncedDigitalInput' in d or 'IncrementalEncoderInput' in d or 'app::devices' in d:
            return 'Devices & music'
        if 'app::ui' in d:
            return 'UI'
        if 'app::Ssd1306' in d:
            return 'Display & I2C'
        if 'app::iwdg' in d:
            return 'Board & app init'
        if 'htim' in d or 'hiwdg' in d or 'uwTick' in d or 'hi2c1' in d or 'hdma_i2c1' in d:
            return 'HAL'
        return 'Other'
    return 'Other'

def main():
    sections,syms=E.load_symbols_resolved(E.ELF)
    secinfo={s.name:(s['sh_addr'],s['sh_size']) for s in sections}
    flash=collections.Counter(); ram=collections.Counter()
    detail=collections.Counter()
    # text line coverage
    cov=E.text_intervals()
    for lo,hi,fn in cov:
        if fn is None:
            # manual hole ranges
            if 0x080000c0<=lo<0x0800025c:
                flash['Startup & runtime']+=hi-lo
            elif 0x08003324<=lo<0x08003376:
                flash['Startup & runtime']+=hi-lo
            elif 0x080033e2<=lo<0x080033fc:
                flash['Startup & runtime']+=hi-lo
            else:
                flash['Other']+=hi-lo
            continue
        c=cat_file(fn)
        flash[c]+=hi-lo
        detail[(c,fn)]+=hi-lo
    # section byte sizes
    flash['Startup & runtime']+=secinfo['.isr_vector'][1]
    flash['Startup & runtime']+=secinfo['.init_array'][1]+secinfo['.fini_array'][1]
    # rodata: symbols + explicit UI strings + fills
    ro_addr,ro_size=secinfo['.rodata']
    rosyms=[s for s in syms if s['sec']=='.rodata']
    rosym_sum=sum(s['size'] for s in rosyms)
    for s in rosyms:
        c=cat_symbol(s['demangled'],'.rodata')
        flash[c]+=s['size']
    # residual = UI string literals 172 + 4 padding
    resid=ro_size-rosym_sum
    flash['UI']+=172
    flash['Other']+=resid-172
    # data (load image in flash + ram)
    da_addr,da_size=secinfo['.data']
    dasyms=[s for s in syms if s['sec']=='.data']
    for s in dasyms:
        c=cat_symbol(s['demangled'],'.data')
        flash[c]+=s['size']
        ram[c]+=s['size']
    flash['Other']+=(da_size-sum(s['size'] for s in dasyms))
    ram['Other']+=(da_size-sum(s['size'] for s in dasyms))
    # bss
    bss_addr,bss_size=secinfo['.bss']
    bsssyms=[s for s in syms if s['sec']=='.bss']
    for s in bsssyms:
        c=cat_symbol(s['demangled'],'.bss')
        ram[c]+=s['size']
    # missing crtbegin bss symbols + fills: runtime objects 25, padding 13
    ram['Startup & runtime']+=25
    ram['Other']+=bss_size-sum(s['size'] for s in bsssyms)-25
    # heap stack
    ram['Heap & stack (reserved)']+=secinfo['._user_heap_stack'][1]
    flash_total=sum(flash.values()); ram_total=sum(ram.values())
    print('FLASH',flash_total,'expected',sum(v[1] for k,v in secinfo.items() if k in ('.isr_vector','.text','.rodata','.init_array','.fini_array','.data')))
    for k,v in flash.most_common(): print(f'  {v:6d} {v/flash_total*100:5.1f}% {k}')
    print('RAM',ram_total,'expected',sum(v[1] for k,v in secinfo.items() if k in ('.data','.bss','._user_heap_stack')))
    for k,v in ram.most_common(): print(f'  {v:6d} {v/ram_total*100:5.1f}% {k}')
    print('total used percent flash', flash_total/16384*100, 'ram', ram_total/4096*100)
    # grouped output: modules below 2% of used grouped into Other (except heap/stack already named)
    def grouped(counter, total, other_threshold=0.02):
        named=[]; other=0
        for k,v in counter.most_common():
            if k in ('Other',):
                other+=v; continue
            if v/total < other_threshold:
                other+=v
            else:
                named.append((k,v))
        named.append(('Other',other))
        return named
    fg=grouped(flash,flash_total); rg=grouped(ram,ram_total)
    print('FLASH GROUPS')
    for k,v in fg: print(f'  {v:6d} {v/flash_total*100:5.1f}% {k}')
    print('RAM GROUPS')
    for k,v in rg: print(f'  {v:6d} {v/ram_total*100:5.1f}% {k}')
    json.dump({'flash':fg,'ram':rg,'flash_total':flash_total,'ram_total':ram_total,
               'flash_raw':dict(flash),'ram_raw':dict(ram)}, open('analysis/module_usage.json','w'), indent=2)
    # dump details
    with open('analysis/detail.csv','w') as f:
        f.write('module,source,bytes\n')
        for (c,fn),n in sorted(detail.items(),key=lambda kv:-kv[1]):
            f.write(f'{c},{fn},{n}\n')
main()
