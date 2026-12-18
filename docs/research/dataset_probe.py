"""Read website JSON literals without executing downloaded JavaScript.
Independent CSV + SQLite round-trip probe; not proof of Basic_S importer support.
"""
import json,re,pathlib,csv,hashlib,sqlite3,decimal,io
root=pathlib.Path(__file__).resolve().parent
source=root.parents[1]/'research/data_engine_phase_f/raw/data.js'
text=source.read_text(encoding='utf8');decoder=json.JSONDecoder(parse_float=decimal.Decimal);objects={}
for m in re.finditer(r'const\s+(\w+)\s*=\s*',text):
    try:objects[m.group(1)],_=decoder.raw_decode(text[m.end():])
    except ValueError:pass
summary={'source':'https://data.suhwanjan.com/data.js?v=20260621','sha256':hashlib.sha256(source.read_bytes()).hexdigest(),'bytes':source.stat().st_size,'encoding':'UTF-8','objects':{},'tests':[]}
for name,value in objects.items():
    summary['objects'][name]={'type':type(value).__name__,'entries':len(value),'keys':list(value)[:12] if isinstance(value,dict) else []}
tables={}
for key,series in objects.get('SNAP',{}).items():
    rows=[]
    for hospital,values in series['data'].items():
        for period,value in zip(series['cols'],values):rows.append([hospital,period,'' if value is None else str(value),'missing' if value is None else 'valid'])
    tables[key]=(['hospital','period_label','value_lexeme','status'],rows)
    if len(tables)==2:break
# Whole row-oriented price snapshot, with missing sidecars (not null->empty loss).
price=objects['PRICE']['selfpay'];keys=list(dict.fromkeys(k for row in price['rows'] for k in row))
tables['selfpay']= (keys+[k+'__missing' for k in keys],
    [['' if row.get(k) is None else str(row[k]) for k in keys]+['1' if row.get(k) is None else '0' for k in keys] for row in price['rows']])
out=root/'benchmarks/public_data';out.mkdir(exist_ok=True)
db=sqlite3.connect(out/'roundtrip.sqlite')
for index,(name,(cols,rows)) in enumerate(tables.items()):
    path=out/(name+'.csv')
    with path.open('w',encoding='utf-8-sig',newline='') as f:csv.writer(f).writerows([cols]+rows)
    with path.open(encoding='utf-8-sig',newline='') as f:loaded=list(csv.reader(f))
    assert loaded==[cols]+rows
    table='dataset_'+str(index);db.execute('DROP TABLE IF EXISTS '+table)
    db.execute('CREATE TABLE '+table+' ('+','.join('c'+str(i)+' TEXT' for i in range(len(cols)))+')')
    db.executemany('INSERT INTO '+table+' VALUES ('+','.join('?'*len(cols))+')',rows);db.commit()
    saved=[list(row) for row in db.execute('SELECT * FROM '+table+' ORDER BY rowid')];assert saved==rows
    db.execute('BEGIN');db.execute('UPDATE '+table+" SET c0=? WHERE rowid=1",('research edit',));db.rollback()
    assert db.execute('SELECT c0 FROM '+table+' WHERE rowid=1').fetchone()[0]==rows[0][0]
    summary['tests'].append(dict(dataset=name,rows=len(rows),columns=cols,missing_empty=sum(v=='' for r in rows for v in r),csv_exact=True,sqlite_exact=True,csv_sha256=hashlib.sha256(path.read_bytes()).hexdigest()))
db.close();db=sqlite3.connect(out/'roundtrip.sqlite')
for index,(_,(_,rows)) in enumerate(tables.items()):assert [list(r) for r in db.execute('SELECT * FROM dataset_'+str(index)+' ORDER BY rowid')]==rows
summary['sqlite_source_id']=db.execute('SELECT sqlite_source_id()').fetchone()[0]
db.close();summary['sqlite_version']=sqlite3.sqlite_version
summary['edit_rollback']=True;summary['numeric_parse']='Decimal; preserve source lexemes, no binary float coercion';summary['date_policy']='Quarter labels preserved verbatim; no guessed Gregorian date'
(out/'report.json').write_text(json.dumps(summary,ensure_ascii=False,indent=2),encoding='utf8')
print(json.dumps(summary,ensure_ascii=True,indent=2))
