# SPDX-License-Identifier: AGPL-3.0-only
from PIL import Image, ImageFont,ImageDraw
with open('build/type.h','w') as out:
 for sz in [14,18,24,30]:
  f=ImageFont.truetype('fonts/InterTight[wght].ttf',sz)
  f.set_variation_by_axes([690])
  print(f'static const unsigned char glyph{sz}[95][{sz*(sz+6)+1}]={{',file=out)
  for i in range(32,127):
   im=Image.new('L',(sz,sz+6))
   ImageDraw.Draw(im).text((0,sz),chr(i),font=f,anchor='ls',fill=255)
   print('{'+str(round(f.getlength(chr(i))))+','+','.join(map(str,im.tobytes()))+'},',file=out)
  print('};',file=out)
