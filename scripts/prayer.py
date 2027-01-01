import json,re,time,urllib.request
from html.parser import HTMLParser
from datetime import datetime
URL='https://gopray.app/au/nsw/parramatta-mosque'
class Text(HTMLParser):
 def __init__(self):
  super().__init__();self.words=[];self.skip=False
 def handle_starttag(self,t,a):
  if t in ['script','style','noscript']:self.skip=True
 def handle_endtag(self,t):
  if t in ['script','style','noscript']:self.skip=False
 def handle_data(self,v):
  if not self.skip:self.words.append(v.strip())
def parse(html):
 p=Text();p.feed(html)
 s=' '.join(' '.join(p.words).split()).lower().replace('’',"'")
 if 'parramatta mosque' not in s or 'marsden' not in s:raise ValueError('Check mosque identity')
 s=s.split('iqamah time',1)[1].split('facilities')[0]
 stamp=re.search(r'last updated\s+(\d+ \w+ \d{4})',s)
 date=datetime.strptime(stamp[1],'%d %B %Y').date().isoformat() if stamp else 'Unknown'
 s=s.split('last updated')[0]
 clock=r'([1-9]|0[1-9]|1[0-2]):([0-5]\d)\s*([ap])\.?m\.?'
 def minute(m):return int(m[1])%12*60+int(m[2])+(720 if m[3]=='p' else 0)
 v={'checked':int(time.time()),'updated':date}
 rows=re.split(r"\b(fajr|dhuhr|asr|maghrib|isha|jumu'?ah)\b",s)
 fields=dict(zip(rows[1::2],rows[2::2]))
 for name in ['fajr','dhuhr','asr','maghrib','isha']:
  val=fields[name].strip()
  m=re.fullmatch(clock,val)
  if m:v[name]=minute(m)
  elif name=='maghrib' and re.fullmatch(r'\d{1,2} min(?:s|utes)? after (?:atha+a?n|adha+n|azaan|sunset)',val):
   v[name]=-int(val.split()[0])
  else:raise ValueError('Check '+name+' format')
 if not (120<=v['fajr']<600 and 660<=v['dhuhr']<900 and 840<=v['asr']<1150 and v['dhuhr']<v['asr']<v['isha']<1440 and (-60<=v['maghrib']<0 or v['asr']<v['maghrib']<v['isha'])):raise ValueError('Check time ranges')
 fri=fields.get("jumu'ah",fields.get('jumuah',''))
 v['friday']=' / '.join('%d:%02d %s'%(int(m[1]),int(m[2]),m[3].upper()+'M') for m in re.finditer(clock,fri))
 if len(v['friday'])>45:raise ValueError('Check Friday listing')
 return v
if __name__=='__main__':
 with urllib.request.urlopen(urllib.request.Request(URL,headers={'User-Agent':'QuarterTurn/1.0 daily mosque timetable'}),timeout=25) as f:
  v=parse(f.read(1500000).decode())
 with open('prayer.json','w') as f:json.dump(v,f)
 print(v)
