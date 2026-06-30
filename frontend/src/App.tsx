import { useEffect, useState } from 'react'
import { LineChart, Line, XAxis, YAxis, Tooltip, ResponsiveContainer } from 'recharts'

interface MemoryStats {
  total: number
  used: number
  free: number
}

interface NetworkStats {
  rx_rate: number
  tx_rate: number
}

interface DiskStats {
  read_rate: number
  write_rate: number
}

interface SystemStats {
  cpu_usage: number
  core_usages?: number[]
  memory: MemoryStats
  network?: NetworkStats
  disk?: DiskStats
}

interface Process {
  pid: number
  name: string
  cpu: number
  memory: number
  threads: number
  state: string
  command: string
}

interface CpuHistoryData {
  time: string
  cpu: number
  [core: string]: number | string
}

function formatBytes(bytes: number) {
  if (bytes === 0) return '0 B'
  const k = 1024
  const sizes = ['B', 'KB', 'MB', 'GB', 'TB']
  const i = Math.floor(Math.log(bytes) / Math.log(k))
  return parseFloat((bytes / Math.pow(k, i)).toFixed(1)) + ' ' + sizes[i]
}

function PaneHeader({ title, icon, rightElement }: { title: string, icon: React.ReactNode, rightElement?: React.ReactNode }) {
  return (
    <div className="pane-header">
      <div className="pane-header-left">
        <span className="pane-header-icon">{icon}</span>
        <span>{title}</span>
      </div>
      <div className="pane-header-actions" style={{display: 'flex', alignItems: 'center', gap: '10px'}}>
        {rightElement}
        <div style={{display: 'flex', gap: '6px'}}>
          <div className="window-action"></div>
          <div className="window-action"></div>
          <div className="window-action"></div>
        </div>
      </div>
    </div>
  )
}

// Generate distinct neon colors for cores
const coreColors = [
  '#39ff14', // Neon green
  '#00ffff', // Cyan
  '#ff00ff', // Magenta
  '#ffff00', // Yellow
  '#ff4500', // Orange Red
  '#1e90ff', // Dodger Blue
  '#ff1493', // Deep Pink
  '#00fa9a', // Medium Spring Green
]

function App() {
  const [sysStats, setSysStats] = useState<SystemStats | null>(null)
  const [cpuHistory, setCpuHistory] = useState<CpuHistoryData[]>([])
  const [processes, setProcesses] = useState<Process[]>([])
  const [search, setSearch] = useState('')
  const [sortCol, setSortCol] = useState<keyof Process>('cpu')
  const [sortDesc, setSortDesc] = useState(true)
  const [viewMode, setViewMode] = useState<'live'|'history'>('live')
  const [numCores, setNumCores] = useState(0)

  useEffect(() => {
    let interval: ReturnType<typeof setInterval>;

    const fetchLiveData = async () => {
      try {
        const sysRes = await fetch('http://localhost:8080/api/system')
        if (sysRes.ok) {
          const stats: SystemStats = await sysRes.json()
          setSysStats(stats)
          
          if (stats.core_usages) {
            setNumCores(stats.core_usages.length)
          }

          setCpuHistory(prev => {
            const now = new Date()
            const timeStr = `${now.getHours()}:${now.getMinutes().toString().padStart(2, '0')}:${now.getSeconds().toString().padStart(2, '0')}`
            
            const newDataPoint: CpuHistoryData = { time: timeStr, cpu: stats.cpu_usage }
            if (stats.core_usages) {
              stats.core_usages.forEach((val, idx) => {
                newDataPoint[`core${idx}`] = val
              })
            }

            const newHistory = [...prev, newDataPoint]
            if (newHistory.length > 60) newHistory.shift() 
            return newHistory
          })
        }
        
        const procRes = await fetch('http://localhost:8080/api/processes')
        if (procRes.ok) {
          setProcesses(await procRes.json())
        }
      } catch (e) {
        console.error("Fetch error", e)
      }
    }

    const fetchHistoryData = async () => {
      try {
        // Fetch last 5 minutes (300 seconds)
        const histRes = await fetch('http://localhost:8080/api/history?limit=300')
        if (histRes.ok) {
          const data = await histRes.json()
          setCpuHistory(data) // The backend already formats it correctly
        }
      } catch (e) {
        console.error("Fetch history error", e)
      }
    }

    if (viewMode === 'live') {
      fetchLiveData() // Initial fetch
      interval = setInterval(fetchLiveData, 1000)
    } else {
      fetchHistoryData()
      interval = setInterval(fetchHistoryData, 5000) // Poll history less frequently
    }

    return () => {
      if (interval) clearInterval(interval)
    }
  }, [viewMode])

  // When switching back to live, clear history to avoid jumping charts
  useEffect(() => {
    if (viewMode === 'live') {
      setCpuHistory([])
    }
  }, [viewMode])


  const handleSort = (col: keyof Process) => {
    if (sortCol === col) {
      setSortDesc(!sortDesc)
    } else {
      setSortCol(col)
      setSortDesc(true)
    }
  }

  const handleKill = async (pid: number) => {
    try {
      const res = await fetch('http://localhost:8080/api/kill', {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
        },
        body: JSON.stringify({ pid })
      });
      if (!res.ok) {
        console.error("Failed to kill process", pid);
      }
    } catch (e) {
      console.error("Error killing process", e);
    }
  }

  const filteredAndSorted = processes
    .filter(p => p.name.toLowerCase().includes(search.toLowerCase()) || p.command.toLowerCase().includes(search.toLowerCase()))
    .sort((a, b) => {
      let aVal = a[sortCol]
      let bVal = b[sortCol]
      if (typeof aVal === 'string' && typeof bVal === 'string') {
        return sortDesc ? bVal.localeCompare(aVal) : aVal.localeCompare(bVal)
      }
      return sortDesc ? (bVal as number) - (aVal as number) : (aVal as number) - (bVal as number)
    })
    .slice(0, 100)

  // SVG Icons
  const CpuIcon = <svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2"><rect x="4" y="4" width="16" height="16" rx="2" ry="2"></rect><rect x="9" y="9" width="6" height="6"></rect></svg>
  const MemIcon = <svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2"><line x1="4" y1="21" x2="4" y2="14"></line><line x1="4" y1="10" x2="4" y2="3"></line><line x1="12" y1="21" x2="12" y2="12"></line><line x1="12" y1="8" x2="12" y2="3"></line><line x1="20" y1="21" x2="20" y2="16"></line><line x1="20" y1="12" x2="20" y2="3"></line></svg>
  const ProcIcon = <svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2"><polyline points="22 12 18 12 15 21 9 3 6 12 2 12"></polyline></svg>
  const NetIcon = <svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2"><polyline points="16 18 22 12 16 6"></polyline><polyline points="8 6 2 12 8 18"></polyline></svg>
  const DiskIcon = <svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2"><line x1="22" y1="12" x2="2" y2="12"></line><path d="M5.45 5.11L2 12v6a2 2 0 0 0 2 2h16a2 2 0 0 0 2-2v-6l-3.45-6.89A2 2 0 0 0 16.76 4H7.24a2 2 0 0 0-1.79 1.11z"></path><line x1="6" y1="16" x2="6.01" y2="16"></line><line x1="10" y1="16" x2="10.01" y2="16"></line></svg>

  const toggleBtn = (
    <div style={{ display: 'flex', gap: '4px', fontSize: '12px' }}>
      <button 
        style={{ background: viewMode === 'live' ? 'var(--accent-green)' : 'transparent', color: viewMode === 'live' ? '#000' : 'var(--text-muted)', border: '1px solid var(--accent-green)', borderRadius: '4px', padding: '2px 8px', cursor: 'pointer', outline: 'none' }}
        onClick={() => setViewMode('live')}
      >Live</button>
      <button 
        style={{ background: viewMode === 'history' ? 'var(--accent-green)' : 'transparent', color: viewMode === 'history' ? '#000' : 'var(--text-muted)', border: '1px solid var(--accent-green)', borderRadius: '4px', padding: '2px 8px', cursor: 'pointer', outline: 'none' }}
        onClick={() => setViewMode('history')}
      >5m History</button>
    </div>
  )

  return (
    <div className="app-workspace">
      
      {/* CPU PANE */}
      <div className="pane pane-cpu">
        <PaneHeader title="CPU History [sysmon]" icon={CpuIcon} rightElement={toggleBtn} />
        <div className="pane-content" style={{ padding: '20px 0 0 0' }}>
          <div className="chart-container">
            <ResponsiveContainer width="100%" height="100%">
              <LineChart data={cpuHistory} margin={{ top: 10, right: 10, left: -20, bottom: 0 }}>
                <XAxis dataKey="time" hide />
                <YAxis domain={[0, 100]} stroke="var(--border-color)" tick={{fill: 'var(--text-muted)', fontSize: 10}} />
                <Tooltip 
                  contentStyle={{ backgroundColor: 'var(--bg-pane)', borderColor: 'var(--border-color)', color: 'var(--text-main)', fontSize: 12, fontFamily: 'var(--font-mono)' }}
                  itemStyle={{ color: 'var(--text-main)' }}
                />
                
                {/* Global CPU is thick white line */}
                <Line type="monotone" dataKey="cpu" name="Global CPU" stroke="#ffffff" strokeWidth={3} dot={false} isAnimationActive={false} />
                
                {/* Individual cores are thinner neon lines */}
                {viewMode === 'live' && Array.from({length: numCores}).map((_, idx) => (
                  <Line 
                    key={`core${idx}`}
                    type="monotone" 
                    dataKey={`core${idx}`} 
                    name={`Core ${idx}`}
                    stroke={coreColors[idx % coreColors.length]} 
                    strokeWidth={1.5} 
                    dot={false} 
                    isAnimationActive={false} 
                  />
                ))}

              </LineChart>
            </ResponsiveContainer>
          </div>
        </div>
      </div>

      {/* MEMORY PANE */}
      <div className="pane pane-memory">
        <PaneHeader title="Memory Diagnostics" icon={MemIcon} />
        <div className="pane-content">
          {sysStats ? (
            <div className="mem-grid" style={{marginTop: 0}}>
              <div className="mem-block">
                <div className="mem-label">TOTAL MEMORY</div>
                <div className="mem-val">{formatBytes(sysStats.memory.total * 1024)}</div>
              </div>
              <div className="mem-block">
                <div className="mem-label">USED MEMORY</div>
                <div className="mem-val" style={{color: '#ef4444'}}>{formatBytes(sysStats.memory.used * 1024)}</div>
              </div>
              <div className="mem-block">
                <div className="mem-label">FREE MEMORY</div>
                <div className="mem-val">{formatBytes(sysStats.memory.free * 1024)}</div>
              </div>
            </div>
          ) : (
            <div style={{ color: 'var(--text-muted)' }}>Loading diagnostics...</div>
          )}
        </div>
      </div>

      {/* IO PANES */}
      <div className="pane-io">
        <div className="pane">
          <PaneHeader title="Network I/O" icon={NetIcon} />
          <div className="pane-content">
            {sysStats && sysStats.network ? (
              <div className="mem-grid" style={{marginTop: 0, gridTemplateColumns: '1fr 1fr'}}>
                <div className="mem-block">
                  <div className="mem-label">RX (Down)</div>
                  <div className="mem-val" style={{fontSize: '1.2rem'}}>{formatBytes(sysStats.network.rx_rate)}/s</div>
                </div>
                <div className="mem-block">
                  <div className="mem-label">TX (Up)</div>
                  <div className="mem-val" style={{fontSize: '1.2rem'}}>{formatBytes(sysStats.network.tx_rate)}/s</div>
                </div>
              </div>
            ) : <div style={{ color: 'var(--text-muted)' }}>No network data</div>}
          </div>
        </div>
        <div className="pane">
          <PaneHeader title="Disk I/O" icon={DiskIcon} />
          <div className="pane-content">
            {sysStats && sysStats.disk ? (
              <div className="mem-grid" style={{marginTop: 0, gridTemplateColumns: '1fr 1fr'}}>
                <div className="mem-block">
                  <div className="mem-label">READ</div>
                  <div className="mem-val" style={{fontSize: '1.2rem'}}>{formatBytes(sysStats.disk.read_rate)}/s</div>
                </div>
                <div className="mem-block">
                  <div className="mem-label">WRITE</div>
                  <div className="mem-val" style={{fontSize: '1.2rem'}}>{formatBytes(sysStats.disk.write_rate)}/s</div>
                </div>
              </div>
            ) : <div style={{ color: 'var(--text-muted)' }}>No disk data</div>}
          </div>
        </div>
      </div>

      {/* PROCESS EXPLORER PANE */}
      <div className="pane pane-processes">
        <PaneHeader title="Process Explorer ~/sysmon" icon={ProcIcon} />
        <div className="pane-content">
          <input 
            type="text" 
            className="search-input" 
            placeholder="> filter by name or command..." 
            value={search}
            onChange={(e) => setSearch(e.target.value)}
          />
          <table className="process-table">
            <thead>
              <tr>
                <th></th>
                <th onClick={() => handleSort('pid')}>PID {sortCol === 'pid' ? (sortDesc ? '▼' : '▲') : ''}</th>
                <th onClick={() => handleSort('name')}>NAME {sortCol === 'name' ? (sortDesc ? '▼' : '▲') : ''}</th>
                <th onClick={() => handleSort('cpu')}>CPU {sortCol === 'cpu' ? (sortDesc ? '▼' : '▲') : ''}</th>
                <th onClick={() => handleSort('memory')}>MEM {sortCol === 'memory' ? (sortDesc ? '▼' : '▲') : ''}</th>
              </tr>
            </thead>
            <tbody>
              {filteredAndSorted.map(p => (
                <tr key={p.pid}>
                  <td style={{ width: '20px' }}>
                    <button className="kill-btn" onClick={() => handleKill(p.pid)} title="Kill Process">×</button>
                  </td>
                  <td style={{ color: 'var(--text-muted)' }}>{p.pid}</td>
                  <td style={{ color: 'var(--text-main)' }}>{p.name.length > 20 ? p.name.substring(0, 17) + '...' : p.name}</td>
                  <td className="text-accent">{p.cpu.toFixed(1)}%</td>
                  <td>{formatBytes(p.memory * 1024)}</td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      </div>

    </div>
  )
}

export default App
