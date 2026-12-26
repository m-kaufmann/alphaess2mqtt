function connectionStatus(kind,text,detail=''){
 const result=node('span',undefined,'connection-state '+kind),symbol=node('span',kind==='ok'?'✓':kind==='warning'?'!':kind==='error'?'×':'○','symbol');
 symbol.setAttribute('aria-hidden','true');result.append(symbol,node('span',text));
 if(detail)result.append(node('span','· '+detail,'connection-detail'));return result;
}
function renderDiagnostics(){
 const d=state.data;if(!d)return;empty($('connections'));
 const add=(label,status)=>{const row=node('div',undefined,'row'),dd=node('dd');dd.append(status);row.append(node('dt',label),dd);$('connections').append(row);};
 add('WLAN',connectionStatus(state.online&&d.wifi_connected?'ok':'error',state.online&&d.wifi_connected?'Verbunden':'Nicht verbunden',state.online&&d.wifi_connected?d.wifi_ssid:''));
 add('Gateway-IP',node('span',d.ip||'Keine IP-Adresse'));
 for(const source of d.devices){const ok=state.online&&source.fresh&&source.complete!==false;add(source.name,connectionStatus(ok?'ok':source.configured?'warning':'neutral',ok?'Lesen erfolgreich':source.configured?'Keine aktuellen Daten':'Deaktiviert',source.host+':'+source.port+(source.protocol==='http'?' · HTTP':' · Modbus')));}
 const p=d.proxy;
 add('ESP-Proxy',connectionStatus(p&&p.enabled?(state.online&&p.listening?'ok':'error'):'neutral',p&&p.enabled?(state.online&&p.listening?'Bereit':'Nicht erreichbar'):'Deaktiviert',p&&p.enabled?(p.ip||d.ip)+':'+p.port:''));
 add('AC-THOR am Proxy',connectionStatus(p&&p.enabled&&state.online&&p.clients>0?'ok':'neutral',p&&p.enabled&&state.online&&p.clients>0?'Verbunden':p&&p.enabled?'Wartet auf Verbindung':'Deaktiviert',p&&p.enabled?p.client_ip:''));
 const m=d.mqtt;add('MQTT',connectionStatus(m&&m.enabled?(state.online&&m.connected?'ok':'warning'):'neutral',m&&m.enabled?(state.online&&m.connected?'Verbunden':'Nicht verbunden'):'Deaktiviert'));
 add('Einrichtungs-AP',connectionStatus('neutral',d.wifi_connected?'Bereit bei WLAN-Ausfall':'Status prüfen',d.ap_ssid+' · 192.168.4.1'));
 rows('diagnostic-details',[
 ['WLAN-Signal',d.wifi_connected?value(d.rssi,'dBm'):'—'],
 ['AC-THOR-Tagesenergie',d.acthor_energy?(d.acthor_energy.complete?'Vollständig':'Unvollständig · JSON enthält beobachtete Tagesanteile'):'Noch unbekannt'],
 ['MQTT angenommen / verworfen',m?m.queued+' / '+m.dropped:'—'],
 ['Proxy weitergeleitet / gesperrt',p?p.forwarded+' / '+p.blocked:'—'],
 ['Proxy Fehler / Timeouts',p?p.errors+' / '+p.timeouts:'—'],
 ['AlphaESS-Upstream-Verbindungen',p&&p.enabled?String(p.upstream_connections):'—']]);
 empty($('diagnosis-rows'));for(const source of d.devices){const tr=node('tr');for(const text of[source.name,source.host+':'+source.port+(source.protocol==='http'?' · HTTP /data.jsn':''),source.protocol==='http'?'—':String(source.unit_id),String(source.successes),String(source.failures),source.attempts?value(source.duration_ms,'ms'):'—',source.message+(source.exception?' ('+source.exception+')':'')])tr.append(node('td',text));$('diagnosis-rows').append(tr);}
 rows('system',[['Gerätekennung',d.device_id],['Betriebszeit',Math.floor(d.uptime_seconds/60)+' min'],['Einrichtungsstand',String(d.revision)],['Freier Heap',value(d.heap_free,'Byte')],['Kleinster freier Heap',value(d.heap_minimum,'Byte')]]);
}
