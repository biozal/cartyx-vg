"""Rebuild the checked-in Cartyx partner catalog from the sibling SRD and Glimdrath projects."""
import json
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
games = root.parent.parent
rules = games / 'cartyx-sim/data/srd-5.2.1'
characters = games / 'glimdrath/client/scripts/character'
output = root / 'Plugins/CartyxPartner/Resources'
traits = (characters / 'species.gd').read_text()
looks = (characters / 'appearance.gd').read_text()
outfits = (characters / 'character_class.gd').read_text()

def colours(s, key):
    return re.findall(r'Color\("([a-f0-9]+)"\)', s.split('const '+key+':')[1].split('= [')[1].split(']')[0])

def table_line(text, label):
    return re.search(r'^\| '+label+r'\s*\|\s*(.*?)\s*\|',text,re.M)[1]

def packages(value):
    return [re.sub(r',? or$', '', p.strip()).rstrip(';') for p in re.split(r'\([ABC]\) ',value)[1:]]

catalog = dict(species=[], jobs=[], origins=[], hair=colours(looks,'HAIR_COLOURS'),
               eye=colours(looks,'EYE_COLOURS'), cloth=colours(looks,'CLOTH_COLOURS'))
lineages = dict(elf=['High Elf','Wood Elf','Drow'],gnome=['Forest','Rock'],tiefling=['Abyssal','Chthonic','Infernal'],
                goliath=['Cloud','Fire','Frost','Hill','Stone','Storm'],
                dragonborn=['Black','Blue','Brass','Bronze','Copper','Gold','Green','Red','Silver','White'])
# Match Boston's gnome residents and allow for the low-set Dragonborn skull.
# This is the whole sprite scale, independent of the player's height slider.
stature = dict(gnome=0.72, dragonborn=1.2)
for key, body in re.findall(r'"(\w+)": \{([^{}]+)\}',traits.split('const ALL :=')[1]):
    shape = re.search(r'Vector2\(([\d.]+), ([\d.]+)\)',body)
    catalog['species'].append(dict(id=key,skin=colours(traits,re.search(r'"skin": (\w+)',body)[1]),
        shape=[float(shape[1]),float(shape[2])] if shape else [1,1], scale=stature.get(key, float(re.search(r'"scale": ([\d.]+)',body)[1])),
        traits=json.loads(re.search(r'"traits": (\[.*?\])',body)[1]),lineages=lineages.get(key,[])))
creation = (rules / 'character-creation.md').read_text()
abilities = ['Strength','Dexterity','Constitution','Intelligence','Wisdom','Charisma']
all_skills = ['Acrobatics','Animal Handling','Arcana','Athletics','Deception','History','Insight','Intimidation',
              'Investigation','Medicine','Nature','Perception','Performance','Persuasion','Religion','Sleight of Hand','Stealth','Survival']
for key, body in re.findall(r'"(\w+)": \{([^{}]+)\}',outfits.split('const ALL :=')[1]):
    rule = (rules / f'classes/{key}.md').read_text()
    raw = re.search(r'^\| '+key.capitalize()+r'\s*\|\s*\d+.*$',creation,re.M)[0]
    skill = table_line(rule,'Skill Proficiencies')
    catalog['jobs'].append(dict(id=key, dye=re.search(r'"cloth": "(.*?)"',body)[1],
         die=int(re.search(r'D(\d+)',table_line(rule,'Hit Point Die'))[1]), role=re.search(r'"role": "(.*?)"',body)[1].replace('squad','party'),
         scores=[int(i) for i in raw.split('|')[2:-1]], saves=table_line(rule,'Saving Throw Proficiencies'),
         picks=int(re.search(r'\d',skill)[0]),skills=all_skills if key=='bard' else [s for s in all_skills if s in skill],
         gear=packages(table_line(rule,'Starting Equipment'))))
for key,body in re.findall(r'^### (Acolyte|Criminal|Sage|Soldier)\n(.*?)(?=\n### |\Z)',(rules/'origins/backgrounds.md').read_text(),re.M|re.S):
    fields=dict(re.findall(r'\*\*(.+?):\*\* (.*)',body))
    catalog['origins'].append(dict(id=key,stats=[abilities.index(i) for i in fields['Ability Scores'].split(', ')],
        feat=fields['Feat'].split(' (see')[0],skills=fields['Skill Proficiencies'].split(' and '),
        tool=fields['Tool Proficiency'].split(' (see')[0].replace('_Choose one kind of_ ',''),gear=packages(fields['Equipment'])))
assert len(catalog['species'])==9 and len(catalog['jobs'])==12 and len(catalog['origins'])==4
assert all(s['skin'] for s in catalog['species'])
assert all(len(j['scores'])==6 and len(j['skills'])>=j['picks'] and j['gear'] for j in catalog['jobs'])
(output/'Catalog.json').write_text(json.dumps(catalog,indent=2,ensure_ascii=False)+'\n')
