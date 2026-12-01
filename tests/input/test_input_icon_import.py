"""Verify lossless span packing and manifest validation without licensed artwork."""
import importlib.util
from pathlib import Path
import json
import hashlib
from PIL import Image
import pytest

ROOT=Path(__file__).resolve().parents[2]
spec=importlib.util.spec_from_file_location('input_icon_import',ROOT/'tools/graphics/import-input-icons.py')
icons=importlib.util.module_from_spec(spec);spec.loader.exec_module(icons)

def test_rgba_runs_preserve_transparency_and_antialiasing():
    source=Image.new('RGBA',(8,8))
    for y in range(2,6):
        for x in range(1,7):source.putpixel((x,y),(240,50,80,127 if x==1 else 255))
    spans=icons.rectangles(source);result=Image.new('RGBA',source.size)
    for x,y,w,h,*color in spans:
        for cy in range(y,y+h):
            for cx in range(x,x+w):result.putpixel((cx,cy),tuple(color))
    assert result.tobytes()==source.tobytes()
    assert len(spans)==2

def test_manifest_maps_keys_and_reuses_idle_for_missing_pressed_state(tmp_path):
    Image.new('RGBA',(128,128),(255,255,255,255)).save(tmp_path/'e.png')
    manifest=tmp_path/'manifest.json';manifest.write_text(json.dumps({'keys':[{'key':69,'idle':'e.png'}]}))
    output=tmp_path/'data.inc'
    assert icons.compile_pack(manifest,output)==1
    data=output.read_text()
    assert '#define TSFP_INPUT_ICONS 1' in data
    table=data.split('input_icon_lookup[256]={\n')[1].split('\n')[0].split(',')
    assert table[69]=='0' and table[70]=='-1'
    manifest.write_text(json.dumps({'keys':[{'key':69,'idle':'e.png'},{'key':69,'idle':'e.png'}]}))
    with pytest.raises(ValueError,match='duplicated'):icons.compile_pack(manifest,output)

def test_rejects_paths_outside_asset_folder(tmp_path):
    manifest=tmp_path/'manifest.json';manifest.write_text(json.dumps({'keys':[{'key':69,'idle':'../e.png'}]}))
    with pytest.raises(ValueError,match='escapes'):icons.compile_pack(manifest,tmp_path/'data.inc')

def test_source_directory_and_integrity(tmp_path):
    source=tmp_path/'source';source.mkdir()
    png=source/'e.png';Image.new('RGBA',(128,128),(255,255,255,255)).save(png)
    manifest=tmp_path/'manifest.json'
    manifest.write_text(json.dumps({'keys':[{'key':69,'idle':'e.png','sha256':hashlib.sha256(png.read_bytes()).hexdigest()}]}))
    assert icons.compile_pack(manifest,tmp_path/'data.inc',source)==1
    Image.new('RGBA',(128,128),(0,0,0,255)).save(png)
    with pytest.raises(ValueError,match='SHA-256'):icons.compile_pack(manifest,tmp_path/'data.inc',source)


def test_controller_bank_is_separate_from_physical_keys(tmp_path):
    Image.new('RGBA',(128,128),(255,255,255,255)).save(tmp_path/'a.png')
    manifest=tmp_path/'manifest.json'
    manifest.write_text(json.dumps({'keys':[{'key':50,'idle':'a.png'}],
        'controller':[{'token':50,'idle':'a.png'}]}))
    output=tmp_path/'data.inc'
    assert icons.compile_pack(manifest,output)==1
    data=output.read_text()
    keys=data.split('input_icon_lookup[256]={\n')[1].split('\n')[0].split(',')
    pads=data.split('input_controller_lookup[256]={\n')[1].split('\n')[0].split(',')
    assert keys[50]=='0' and pads[50]=='1' and pads[51]=='-1'


def test_wide_key_face_keeps_its_caption_height(tmp_path):
    image=Image.new('RGBA',(128,128))
    for y in range(32,100):
        for x in range(128):image.putpixel((x,y),(255,255,255,255))
    image.save(tmp_path/'space.png')
    manifest=tmp_path/'manifest.json'
    manifest.write_text(json.dumps({'keys':[{'key':32,'idle':'space.png'}]}))
    output=tmp_path/'data.inc';icons.compile_pack(manifest,output)
    assert ',1.529412f}' in output.read_text()


def test_original_single_pixel_detail_is_preserved(tmp_path):
    image=Image.new('RGBA',(128,128))
    image.putpixel((127,127),(15,25,35,45))
    image.save(tmp_path/'fine.png')
    manifest=tmp_path/'manifest.json'
    manifest.write_text(json.dumps({'keys':[{'key':69,'idle':'fine.png'}]}))
    output=tmp_path/'data.inc';assert icons.compile_pack(manifest,output)==1
    data=output.read_text()
    assert '#define TSFP_INPUT_ICON_SIZE 128' in data
    assert '{127,127,1,1,15,25,35,45}' in data


def test_smoothed_mouse_edge_composes_once_and_caches(tmp_path):
    import os
    import subprocess
    from native_compiler import native_compiler
    renderer=(ROOT/'src/interface/pc_input_icons.inc').read_text()
    helper=renderer.split('static const PcInputIconSpan *input_icon_edged',1)[1].split('static void input_icon_image',1)[0]
    source=tmp_path/'edge.c'
    source.write_text(r"""
#include <stdlib.h>
#include <math.h>
#include <assert.h>
#define TSFP_INPUT_ICON_SIZE 32
typedef struct {unsigned char x,y,w,h,r,g,b,a;} PcInputIconSpan;
typedef struct {unsigned first,count;float scale;} PcInputIconImage;
static const PcInputIconSpan input_icon_spans[]={
{10,10,12,12,20,30,40,255},{10,10,12,12,21,30,40,255},
{10,10,12,12,22,30,40,255},{10,10,12,12,23,30,40,255},
{10,10,12,12,24,30,40,255},{10,10,12,12,25,30,40,255}};
static const PcInputIconImage input_icons[12]={
{0,1,1},{1,1,1},{2,1,1},{3,1,1},{4,1,1},{5,1,1}};
static const PcInputIconSpan *input_icon_edged
"""+helper+r"""
int main(void){
    unsigned n=0;PcInputIconImage empty={0,0,1};
    assert(!input_icon_edged(empty,&n));
    PcInputIconImage image=input_icons[0];
    const PcInputIconSpan *out=input_icon_edged(image,&n);
    assert(out && n);unsigned char rgba[32][32][4]={0};
    for(unsigned i=0;i<n;i++)for(unsigned y=out[i].y;y<out[i].y+out[i].h;y++)
        for(unsigned x=out[i].x;x<out[i].x+out[i].w;x++){
            assert(!rgba[y][x][3]);
            rgba[y][x][0]=out[i].r;rgba[y][x][1]=out[i].g;
            rgba[y][x][2]=out[i].b;rgba[y][x][3]=out[i].a;
        }
    assert(rgba[15][15][0]==20 && rgba[15][15][1]==30 && rgba[15][15][2]==40 && rgba[15][15][3]==255);
    assert(rgba[15][9][0]==255 && rgba[15][9][3]>0 && rgba[15][9][3]<=102);
    assert(!rgba[0][0][3] && !rgba[8][8][3]);
    unsigned again=0;assert(input_icon_edged(image,&again)==out && again==n);
    for(unsigned i=1;i<6;i++){
        PcInputIconImage other=input_icons[i];unsigned amount=0;
        const PcInputIconSpan *next=input_icon_edged(other,&amount);
        assert(next && next!=out && amount);
        assert(input_icon_edged(other,&again)==next && again==amount);
    }
    assert(input_icon_edged(image,&again)==out && again==n);
    return 0;
}
""")
    compiler,env=native_compiler(tmp_path)
    exe=tmp_path/('edge.exe' if os.name=='nt' else 'edge')
    args=([compiler,'/nologo','/std:c11',str(source),'/Fe:'+str(exe)] if os.name=='nt' else
          [compiler,'-std=c11','-Wall','-Wextra','-Werror',str(source),'-o',str(exe),'-lm'])
    subprocess.run(args,cwd=tmp_path,env=env,check=True,timeout=60)
    subprocess.run([str(exe)],check=True,timeout=10)
