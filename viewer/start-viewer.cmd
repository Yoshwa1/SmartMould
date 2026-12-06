@echo off
cd /d "%~dp0"
echo Keep this window open while using the SmartMould viewer. Press Ctrl+C to stop.
python -c "from http.server import ThreadingHTTPServer,SimpleHTTPRequestHandler; import webbrowser; server=ThreadingHTTPServer(('127.0.0.1',0),SimpleHTTPRequestHandler); url='http://127.0.0.1:'+str(server.server_port)+'/'; print(url,flush=True); webbrowser.open(url); server.serve_forever()"
if errorlevel 1 pause
