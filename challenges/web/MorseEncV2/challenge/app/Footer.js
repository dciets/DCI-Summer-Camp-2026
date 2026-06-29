'use client'

import { useState, useEffect } from 'react'

export default function Footer() {
  const [version, setVersion] = useState('')

  useEffect(() => {
    fetch('/package.json')
      .then(res => res.json())
      .then(pkg => setVersion(pkg.version))
      .catch(() => {})
  }, [])

  return (
    <footer style={{ marginTop: '3rem', fontSize: '0.8rem', color: '#bbb', textAlign: 'center' }}>
      {version && <>MorseEncV2 v{version}</>}
    </footer>
  )
}
