"""Read-only public metadata collection, no dependencies or credentials."""
import urllib.request,json,pathlib,base64,concurrent.futures
root=pathlib.Path(__file__).resolve().parent;raw=root/'sources';raw.mkdir(exist_ok=True)
def get(url):
    with urllib.request.urlopen(urllib.request.Request(url,headers={'User-Agent':'BasicS-academic-research'}),timeout=25) as f:return f.read()
def github(repo):
    result={'repository':'https://github.com/'+repo,'accessed':'2026-12-03','dependency_added':False}
    try:
        commit=json.loads(get('https://api.github.com/repos/'+repo+'/commits/HEAD'));result['sha']=commit['sha'];result['commit_date']=commit['commit']['committer']['date']
        try:
            release=json.loads(get('https://api.github.com/repos/'+repo+'/releases/latest'));result['latest_release_metadata']=release['tag_name']
        except Exception as e:result['latest_release_metadata']='unavailable: '+str(e)
        result['version']='HEAD snapshot '+result['sha']+' (not release checkout)'
        try:
            license=json.loads(get('https://api.github.com/repos/'+repo+'/license?ref='+result['sha']));result['license']=license['license']['spdx_id'];result['license_url']=license['html_url']
            (raw/(repo.replace('/','_')+'_LICENSE.txt')).write_bytes(base64.b64decode(license['content']))
        except Exception as e:result['license']='manual verification required: '+str(e)
    except Exception as e:result['error']=str(e)
    return result
repos=['apache/arrow','duckdb/duckdb','pola-rs/polars','sqlite/sqlite','uxlfoundation/oneTBB','HDFGroup/hdf5']
with concurrent.futures.ThreadPoolExecutor(max_workers=3) as pool:results=list(pool.map(github,repos))
eigen={'repository':'https://gitlab.com/libeigen/eigen','accessed':'2026-12-03','dependency_added':False}
try:
    commit=json.loads(get('https://gitlab.com/api/v4/projects/libeigen%2Feigen/repository/commits?per_page=1'))[0];eigen.update(sha=commit['id'],version='HEAD snapshot',commit_date=commit['committed_date'])
    license=get('https://gitlab.com/libeigen/eigen/-/raw/'+commit['id']+'/COPYING.MPL2');(raw/'Eigen_LICENSE.txt').write_bytes(license);eigen['license']='MPL-2.0'
except Exception as e:eigen['error']=str(e)
results.append(eigen);(raw/'open_source_metadata.json').write_text(json.dumps(results,indent=2),encoding='utf8')
print(json.dumps(results,indent=2))
