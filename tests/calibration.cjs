'use strict';
const assert=require('node:assert/strict'), C=require('../calibration.js');
const p=(index,id='same model')=>({index,id,mapping:'standard',axes:[0,0,0,0],buttons:Array.from({length:8},()=>({value:0}))});
assert(C.supported(p(0)));assert(!C.supported({...p(0),mapping:''}));assert(!C.supported({...p(0),axes:[0,0]}));assert(!C.supported({...p(0),axes:[0,0,NaN,0]}));
const w={identity:C.identity(p(0))};assert(C.same(p(0),w));assert(!C.same(p(1),w));assert(!C.same(p(0,'different'),w));assert(!C.same(null,w));
function data(){return{rest:Array.from({length:40},()=>({L:[.02,-.01],R:[0,.01]})),bucket:{L:Array(36).fill(1),R:Array(36).fill(1)},mm:{L:{minx:-.9,maxx:.9,miny:-.9,maxy:.9},R:{minx:-.9,maxx:.9,miny:-.9,maxy:.9}},tmin:[.02,.04],tmax:[.8,.95]}}
let d=data();
assert(C.rangeReady(d));assert(C.triggersReady(d));assert.equal(C.circErr(d.bucket.L),0);
assert(C.circErr(Array.from({length:36},(_,i)=>i%2?.8:1))>0);
assert.equal(C.circErr(Array(36).fill(0)),null);
const full=C.profile(d,'same model','2026-12-20T00:00:00Z');assert(full);assert.equal(full.L.dz,.03);assert.deepEqual(full.trg.min,[.02,.04]);assert.deepEqual(full.trg.max,[.8,.95]);assert.deepEqual(C.applyStick(full.L,.02,-.01),[0,0]);assert.deepEqual(C.applyStick({...full.L,cx:0,cy:0,dz:0},0,0),[0,0]);
assert(C.applyStick(full.L,.9,.9).every(Number.isFinite));
assert.equal(C.applyTrg({min:.02,max:.8},.8),1);
d=data();d.bucket.R.fill(0);assert(!C.rangeReady(d));assert(!C.profile(d,'same model','2026-12-20T00:00:00Z'));
d=data();d.bucket.L.fill(0,0,9);assert(!C.rangeReady(d));d=data();d.rest.length=1;assert(!C.rangeReady(d));
d=data();d.tmax[1]=.1;assert(!C.triggersReady(d));
for(const bad of [{...full,v:2},{...full,L:{...full.L,dz:1}},{...full,L:{...full.L,cx:NaN}},{...full,L:{...full.L,rim:[1]}},{...full,R:{...full.R,minx:1}},{...full,trgAvg:{min:.8,max:.2}},{...full,at:'invalid'}])assert(!C.validate(bad));
assert.deepEqual(C.validate(full),full);
console.log('Calibration tests passed');
